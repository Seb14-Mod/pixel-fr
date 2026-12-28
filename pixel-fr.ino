// ════════════════════════════════════════════════════════════════════════
//  Firmware « pixel-fr » pour le GeekMagic Pixel64x32 (ESP32-D0WD-V3).
//  Remplace le firmware d'origine : horloge, météo, bourse en euros, images,
//  le tout en français. Réglages : config.h. Documentation : LISEZMOI.md.
//
//  SÉCURITÉ, à deux niveaux :
//  1. Retour automatique (prouvé sur l'appareil le 22/11/2026) : ce firmware
//     ne se déclare valide qu'une fois le WiFi connecté, l'écran initialisé
//     et TOUS les écrans parcourus au moins une fois (images comprises). S'il
//     plante, se bloque ou n'y arrive pas en 5 minutes, l'appareil revient
//     seul au firmware précédent.
//  2. Après validation : 3 redémarrages de suite causés par un plantage →
//     rebascule sur l'autre emplacement (le firmware précédent).
//  3. Chien de garde de la boucle (v1.9) : si la boucle principale reste
//     bloquée plus de 30 s (écran figé, page web muette), l'appareil
//     redémarre seul ; ce qui était en cours est affiché sur la page.
// ════════════════════════════════════════════════════════════════════════

#include "commun.h"
#include "plantage.h"  // v1.22 : enregistreur de plantage (cause, adresse, pile d'appels)
#include "memoire.h"  // v1.23 : mémoire utile et journal des manques
#include "texte.h"  // (v1.12 : secrets.h, facultatif, est inclus par reseau.h)
#include "icones.h"
#include "reglages.h"
#include "reseau.h"
#include "donnees.h"
#include "ecrans.h"
#include "horloges.h"
#include "ephemeride.h"
#include "images.h"
#include "sequence.h"
#include "web.h"
#include <Preferences.h>
#include <esp_task_wdt.h>

// Empêche Arduino de valider ce firmware dès le démarrage (voir gererValidation).
extern "C" bool verifyRollbackLater() { return true; }

static const uint8_t BROCHE_BOUTON = 32;  // actif à l'état bas (relevé le 22/11/2026)
static const uint8_t BROCHE_OE = 15;      // Output Enable du panneau HUB75
static const uint32_t VALIDATION_APRES_MS = 30000;
static const uint32_t ABANDON_APRES_MS = 300000;
static const int PLANTAGES_MAX = 3;
static const uint32_t STABLE_APRES_MS = 300000;  // remise à zéro du compteur de plantages
static const uint32_t CHIEN_DE_GARDE_S = 30;     // v1.9 : boucle bloquée plus longtemps → redémarrage
static const uint32_t CLE_ETAPE = 0x50495846;    // « PIXF » : etapeBoucle (mémoire RTC) est valable
RTC_NOINIT_ATTR uint32_t cleEtape;

// --- Heure ------------------------------------------------------------------
// WiFi : voir reseau.h (v1.8).

// Fuseau horaire et serveur de temps des réglages, AU DÉMARRAGE seulement :
// configTzTime() redémarre le service de temps (SNTP) dans la pile réseau
// lwIP, ce qui n'est pas sûr pendant que la tâche réseau travaille (en 1.8,
// appelé depuis la page web, il a cassé toutes les connexions jusqu'au
// redémarrage suivant). Deux serveurs publics en renfort.
void appliquerHeure() {
  configTzTime(fuseauNomme(reglages.fuseau).posix, reglages.serveurNtp, "pool.ntp.org", "time.google.com");
}

// Changement de fuseau en marche (v1.8.1) : seulement la règle de l'heure
// locale, sans toucher au réseau. Le serveur de temps, lui, attend le
// prochain redémarrage.
void appliquerFuseau() {
  setenv("TZ", fuseauNomme(reglages.fuseau).posix, 1);
  tzset();
}

// --- Écran et luminosité --------------------------------------------------

uint8_t pourcentVers255(int pct) {
  if (pct <= 0) return 0;
  int v = (pct * 255 + 50) / 100;
  return v < 1 ? 1 : (v > 255 ? 255 : v);
}

bool estLaNuit() {
  struct tm t;
  if (!reglages.modeNuit || !heureLocale(t)) return false;  // v1.8 : interrupteur du mode nuit
  int debut = reglages.nuitDebut, fin = reglages.nuitFin;
  return debut == fin ? false
       : debut > fin  ? (t.tm_hour >= debut || t.tm_hour < fin)
                      : (t.tm_hour >= debut && t.tm_hour < fin);
}

// Aperçu demandé par le curseur de la page de réglages : appliqué tout de
// suite, puis retour au réglage enregistré après 20 s sans nouvel aperçu.
int apercuPct = -1;  // -1 = pas d'aperçu en cours
uint32_t apercuDepuis = 0;
const uint32_t DUREE_APERCU_MS = 20000;

uint8_t luminositeVoulue() {
  if (ecranEteint) return 0;
  if (apercuPct >= 0) return pourcentVers255(apercuPct);
  return pourcentVers255(estLaNuit() ? reglages.lumNuitPct : reglages.lumJourPct);
}

uint8_t luminositeAppliquee = 255;
uint32_t derniereVerifLuminosite = 0;
uint8_t luminositeActuelle() { return luminositeAppliquee; }
bool apercuEnCours() { return apercuPct >= 0; }

void initialiserEcran() {
  toile = new GFXcanvas16(LARGEUR, HAUTEUR);
  toile->cp437(true);  // indispensable pour les caractères accentués
  toile->setTextWrap(false);

  HUB75_I2S_CFG config(LARGEUR, HAUTEUR, 1);  // brochage par défaut = celui de GeekMagic
  config.double_buff = true;
  ecran = new MatrixPanel_I2S_DMA(config);
  ecranOk = ecran->begin();
  if (ecranOk) {
    luminositeAppliquee = luminositeVoulue();
    ecran->setBrightness8(luminositeAppliquee);
    ecran->clearScreen();
  }
}

void appliquerLuminosite() {
  if (!ecranOk) return;
  derniereVerifLuminosite = millis();
  uint8_t voulue = luminositeVoulue();
  if (voulue != luminositeAppliquee) {
    ecran->setBrightness8(voulue);
    luminositeAppliquee = voulue;
  }
}

void apercuLuminosite(int pct) {  // pct < 0 : fin de l'aperçu
  apercuPct = pct;
  apercuDepuis = millis();
  appliquerLuminosite();
}

void gererLuminosite() {  // fin d'aperçu, et toutes les 10 s : bascule jour / nuit
  if (apercuPct >= 0 && millis() - apercuDepuis >= DUREE_APERCU_MS) apercuLuminosite(-1);
  else if (millis() - derniereVerifLuminosite >= 10000) appliquerLuminosite();
}

// --- Bouton : clic court = écran suivant ; appui long = éteindre / rallumer --

bool boutonBrut = HIGH, boutonStable = HIGH, appuiLongTraite = false;
uint32_t dernierChangementBouton = 0, debutAppui = 0;

void lireBouton() {
  bool lu = digitalRead(BROCHE_BOUTON);
  uint32_t maintenant = millis();
  if (lu != boutonBrut) {
    boutonBrut = lu;
    dernierChangementBouton = maintenant;
  }
  if (maintenant - dernierChangementBouton > 50 && boutonBrut != boutonStable) {  // anti-rebond
    boutonStable = boutonBrut;
    if (boutonStable == LOW) {
      debutAppui = maintenant;
      appuiLongTraite = false;
    } else if (!appuiLongTraite) {
      if (ecranEteint) { ecranEteint = false; appliquerLuminosite(); }
      else passerEcranSuivant();
    }
  }
  if (boutonStable == LOW && !appuiLongTraite && maintenant - debutAppui > 1500) {
    appuiLongTraite = true;
    ecranEteint = !ecranEteint;
    appliquerLuminosite();
  }
}

// --- Validation du firmware (retour automatique) --------------------------

// v1.9 : un tour complet des écrans OU 3 minutes sans incident. Avant, il
// fallait un tour complet : avec de longues durées (8 écrans × 60 s), le
// tour dépassait les 5 minutes et toute mise à jour serait revenue en arrière.
static const uint32_t VALIDATION_SANS_TOUR_MS = 180000;
// v1.12 : sans réseau connu (premier démarrage, box absente), le point d'accès
// de configuration compte comme un WiFi qui marche : sinon, l'écran d'un
// nouvel utilisateur reviendrait au firmware précédent avant qu'il ait pu
// choisir son réseau.
void gererValidation() {
  if (firmwareValide) return;
  bool wifiOk = WiFi.status() == WL_CONNECTED || (modeSecours && (uint32_t)WiFi.softAPIP() != 0);
  if (wifiOk && ecranOk && millis() > VALIDATION_APRES_MS &&
      (cyclesTermines >= 1 || millis() > VALIDATION_SANS_TOUR_MS)) {
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
      firmwareValide = true;
      Preferences p;  // v1.18 : mise à jour réussie, compteur de relances remis à zéro
      if (p.begin("pixelfr", false)) {
        if (p.getInt("maj_relances", 0)) p.putInt("maj_relances", 0);
        // v1.22 : et celui des plantages (surveillerPlantages n'est pas appelé
        // au premier démarrage d'une mise à jour : il restait à sa valeur d'avant).
        if (p.getInt("plantages", 0)) p.putInt("plantages", 0);
        p.end();
      }
    }
  } else if (millis() > ABANDON_APRES_MS) {
    redemarrer();  // non validé → le chargeur revient au firmware précédent
  }
}

// --- Filet après validation : plantages à répétition -----------------------

int plantagesSuccessifs = 0;
bool compteurRemisAZero = false;

void surveillerPlantages() {
  esp_reset_reason_t r = esp_reset_reason();
  bool plantage = r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT;
  Preferences p;
  p.begin("pixelfr", false);
  int avant = p.getInt("plantages", 0);
  plantagesSuccessifs = plantage ? avant + 1 : 0;
  if (plantagesSuccessifs != avant) p.putInt("plantages", plantagesSuccessifs);
  if (plantagesSuccessifs >= PLANTAGES_MAX) {
    p.putInt("plantages", 0);
    p.end();
    // L'autre emplacement contient le firmware précédent : on y retourne.
    const esp_partition_t *autre = esp_ota_get_next_update_partition(NULL);
    if (autre && esp_ota_set_boot_partition(autre) == ESP_OK) redemarrer();
    return;
  }
  p.end();
}

void remettreCompteurAZero() {  // après 5 minutes sans plantage
  if (compteurRemisAZero || plantagesSuccessifs == 0 || millis() < STABLE_APRES_MS) return;
  Preferences p;
  p.begin("pixelfr", false);
  p.putInt("plantages", 0);
  p.end();
  plantagesSuccessifs = 0;
  compteurRemisAZero = true;
}

// v1.18 : mise à jour qui n'a pas démarré. Parfois, juste après l'envoi d'un
// firmware, l'appareil redémarre sur le chien de garde AVANT que la nouvelle
// version ne s'exécute (étape « web mise a jour du firmware » encore en mémoire
// RTC) : le chargeur de démarrage la marque « abandonnée » et revient à
// l'ancienne (2 envois sur ~7 le 08/12/2026, le second envoi passait toujours).
// La nouvelle version est intacte dans l'autre emplacement : on la relance
// d'ici, 2 fois au plus (compteur en mémoire NVS), au lieu de renvoyer le fichier.
static const int RELANCES_MAJ_MAX = 2;
// (relancesVues, dans commun.h : compteur lu au démarrage, affiché dans /etat.json)
esp_ota_img_states_t etatOtaCourant() {
  esp_ota_img_states_t e = ESP_OTA_IMG_UNDEFINED;
  esp_ota_get_state_partition(esp_ota_get_running_partition(), &e);
  return e;
}
void relancerMiseAJourAvortee(esp_reset_reason_t cause) {
  Preferences p;
  if (!p.begin("pixelfr", false)) return;
  int n = p.getInt("maj_relances", 0);
  // Chien de garde (matériel « 7 » observé ; interruptions ou tâche aussi) ET
  // étape encore celle de l'envoi : la nouvelle version n'a jamais démarré.
  bool chienDeGarde = cause == ESP_RST_WDT || cause == ESP_RST_INT_WDT || cause == ESP_RST_TASK_WDT;
  bool apresEnvoi = chienDeGarde && (!strcmp(etapeAvantRedemarrage, "web mise a jour du firmware") ||
                                     !strcmp(etapeAvantRedemarrage, "relance de la mise a jour"));
  const esp_partition_t *autre = esp_ota_get_next_update_partition(NULL);
  esp_ota_img_states_t etat = ESP_OTA_IMG_UNDEFINED;
  bool avortee = apresEnvoi && autre && esp_ota_get_state_partition(autre, &etat) == ESP_OK && etat == ESP_OTA_IMG_ABORTED;
  if (!avortee || n >= RELANCES_MAJ_MAX) {
    if (avortee) snprintf(derniereErreur, sizeof derniereErreur, "mise a jour : la nouvelle version n'a pas demarre (%d relances), renvoyez le fichier", n);
    if (n) p.putInt("maj_relances", 0);
    p.end();
    return;
  }
  p.putInt("maj_relances", n + 1);
  p.end();
  noterEtape("relance de la mise a jour");
  if (esp_ota_set_boot_partition(autre) == ESP_OK) redemarrer();  // la redevient « nouvelle »
}

// Essai de la relance (v1.18) : après /diagnostic/echec-maj, le PROCHAIN
// firmware installé, au tout début de son premier démarrage, reproduit l'échec
// observé (étape « web mise a jour du firmware », chien de garde matériel RTC)
// une seule fois. L'ancienne version doit alors le relancer d'elle-même.
#include "esp_cpu.h"
void simulerEchecMiseAJour() {
  Preferences p;
  if (!p.begin("pixelfr", false)) return;
  relancesVues = p.getInt("maj_relances", 0);
  bool simuler = p.getBool("simul_echec", false) && etatOtaCourant() == ESP_OTA_IMG_PENDING_VERIFY;
  if (simuler) p.remove("simul_echec");
  p.end();
  if (!simuler) return;
  noterEtape("web mise a jour du firmware");
  // Interruptions coupées : le chien de garde des interruptions (actif dès le
  // démarrage, 300 ms) redémarre l'appareil. Essai du 08/12 avec le chien de
  // garde RTC : il ne s'est PAS déclenché et l'appareil est resté bloqué (il a
  // fallu le débrancher). Filet : au bout de 3 s, redémarrage direct.
  portDISABLE_INTERRUPTS();
  uint32_t debut = esp_cpu_get_ccount();
  while (esp_cpu_get_ccount() - debut < 3UL * 240000000UL) {}
  esp_restart_noos_dig();
}

// v1.12 : après un changement de réseau, l'adresse de la page de réglages
// défile 3 fois sur l'écran (une seule fois : le drapeau est effacé).
void annoncerAdresse() {
  if (WiFi.status() != WL_CONNECTED) return;
  Preferences p;
  if (!p.begin("pixelfr", false)) return;
  bool montrer = p.getBool("montrer_ip", false);
  if (montrer) p.remove("montrer_ip");
  p.end();
  if (!montrer) return;
  char texte[96];
  snprintf(texte, sizeof texte, "%s http://%s", T("Page de réglages :", "Settings page:"), WiFi.localIP().toString().c_str());
  ajouterNotification(texte, 3, 3);  // vert, 3 passages
}

// --- Démarrage ------------------------------------------------------------

void setup() {
  // v1.9 : après un redémarrage forcé (chien de garde, plantage), la mémoire
  // RTC dit ce que faisait la boucle ; elle n'a pas de sens après une coupure.
  esp_reset_reason_t cause = esp_reset_reason();
  if (cleEtape == CLE_ETAPE && (cause == ESP_RST_TASK_WDT || cause == ESP_RST_PANIC ||
                                cause == ESP_RST_INT_WDT || cause == ESP_RST_WDT)) {
    etapeBoucle[sizeof etapeBoucle - 1] = 0;
    strlcpy(etapeAvantRedemarrage, etapeBoucle, sizeof etapeAvantRedemarrage);
  }
  cleEtape = CLE_ETAPE;
  lirePlantage(cause);              // v1.22 : plantage noté avant ce redémarrage ?
  installerEnregistreurPlantage();  // v1.22 : cœur 1 (le cœur 0 : tacheReseau)
  noterEtape("demarrage");
  surveillerMemoire();              // v1.23 : note chaque réservation refusée (memoire.h)
  installerReserve();               // v1.23 : bloc réservé aux connexions et aux images (reserve.h)
  simulerEchecMiseAJour();          // v1.18 : essai demandé par /diagnostic/echec-maj (une seule fois)
  relancerMiseAJourAvortee(cause);  // v1.18 (redémarre si une mise à jour est à relancer)

  esp_ota_get_state_partition(esp_ota_get_running_partition(), &etatOta);
  firmwareValide = etatOta != ESP_OTA_IMG_PENDING_VERIFY;
  if (firmwareValide) surveillerPlantages();  // avant validation, le chargeur s'en charge

  pinMode(BROCHE_OE, OUTPUT);  // écran éteint jusqu'à son initialisation
  digitalWrite(BROCHE_OE, HIGH);
  pinMode(BROCHE_BOUTON, INPUT_PULLUP);
  verrou = xSemaphoreCreateMutex();
  verrouReseau = xSemaphoreCreateMutex();
  chargerReglages();    // mémoire NVS, sinon valeurs par défaut de config.h

  // v1.12 : la mémoire de fichiers avant le WiFi (on y lit le réseau GeekMagic).
  systemeFichiersOk = LittleFS.begin(false);  // false = ne JAMAIS formater
  if (systemeFichiersOk) listerImages();
  // (v1.9 : le décodeur GIF est préparé à chaque ouverture d'image, voir images.h)

  connecterWifi();      // 1. WiFi et page de secours d'abord
  demarrerWeb();
  appliquerHeure();
  annoncerAdresse();

  initialiserEcran();   // 2. écran ensuite

  xTaskCreatePinnedToCore(tacheReseau, "reseau", TAILLE_PILE_RESEAU, nullptr, 1, &tacheReseauPoignee, 0);
  commencerSequence();

  // Chien de garde de la boucle (v1.9) : délai porté à 30 s (5 s par défaut),
  // puis la boucle s'y inscrit ; Arduino le nourrit à chaque tour de loop(),
  // les envois longs (firmware, images) le nourrissent eux-mêmes.
  esp_task_wdt_init(CHIEN_DE_GARDE_S, true);
  enableLoopWDT();
}

void loop() {
  noterEtape("web");
  uint32_t debutWeb = millis();
  serveur.handleClient();
  if (strcmp(etapeBoucle, "web") || millis() - debutWeb > 3) {  // v1.23 : une page vient d'être servie (memoire.h)
    strlcpy(dernierWeb, etapeBoucle, sizeof dernierWeb);
    if (strlen(etapeBoucle) >= sizeof dernierWeb) dernierWeb[0] = 0;  // nom d'image : coupé au milieu d'un accent, on s'en passe
    dernierWebMillis = millis() | 1;
  }
  lireBouton();
  ecranEnCours = nomEcranAffiche();
  pageEnCours = sousPage;
  noterEtape(ecranEnCours);
  gererSequence();
  noterEtape("luminosite, validation, wifi");
  gererLuminosite();
  gererValidation();
  remettreCompteurAZero();
  gererReseauSecours();
  surveillerWifi();  // v1.23
  delay(1);
}
