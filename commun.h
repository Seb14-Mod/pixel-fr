// Éléments partagés par tout le firmware : écran, toile de dessin, couleurs,
// état global. Le firmware forme une seule unité de compilation (les .h sont
// inclus une fois par pixel-fr.ino).
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Adafruit_GFX.h>

// Même ordre que NOMS_ECRANS (reglages.h). Les deux derniers ne se choisissent
// pas dans l'ordre des écrans : ils interrompent la séquence (v1.7).
// ECRAN_BOURSE2 (v1.9) : les cours sur une image de fond (« Bourse II »).
enum TypeEcran { ECRAN_HORLOGE, ECRAN_METEO, ECRAN_BOURSE, ECRAN_IMAGES, ECRAN_MESSAGE, ECRAN_COMPTE,
                 ECRAN_EPHEMERIDE, ECRAN_BOURSE2, ECRAN_NOTIFICATION, ECRAN_PLUIE };

#include "config.h"

static const char *const VERSION_FIRMWARE = "pixel-fr 1.23";

// Langue de l'écran (v1.10) : 0 = français, 1 = anglais (réglage « langue »,
// recopié ici par appliquerReglages / chargerReglages). T("…", "…") choisit le texte.
volatile uint8_t langue = 0;
inline const char *T(const char *fr, const char *en) { return langue ? en : fr; }
static const int LARGEUR = 64;
static const int HAUTEUR = 32;
static const int MAX_ACTIONS = 10;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
// Couleur 0xRRGGBB (réglages, sélecteur de couleur de la page web) → écran.
inline uint16_t couleur565(uint32_t c) { return rgb((uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c); }
constexpr uint16_t NOIR = 0;
constexpr uint16_t BLANC = rgb(255, 255, 255);
constexpr uint16_t GRIS = rgb(150, 150, 150);
constexpr uint16_t JAUNE = rgb(255, 200, 0);
constexpr uint16_t ORANGE = rgb(255, 130, 0);
constexpr uint16_t CYAN = rgb(0, 200, 255);
constexpr uint16_t BLEU = rgb(60, 120, 255);
constexpr uint16_t VERT = rgb(40, 220, 70);
constexpr uint16_t ROUGE = rgb(255, 60, 40);

MatrixPanel_I2S_DMA *ecran = nullptr;
GFXcanvas16 *toile = nullptr;      // tout est dessiné ici, puis copié vers l'écran
bool ecranOk = false;
bool ecranEteint = false;          // appui long sur le bouton
bool modeSecours = false;          // point d'accès de configuration « Pixel-XXXX » actif (v1.12)
bool systemeFichiersOk = false;
bool firmwareValide = false;
esp_ota_img_states_t etatOta = ESP_OTA_IMG_UNDEFINED;
SemaphoreHandle_t verrou = nullptr;  // protège les données météo / bourse
// v1.9 : chacun son tour entre une connexion sécurisée (≈ 45 Ko de mémoire,
// tâche réseau) et l'envoi d'une image à la page web (boucle) : ensemble, la
// mémoire manquait (images coupées, cours en échec).
SemaphoreHandle_t verrouReseau = nullptr;
// v1.17 : pile de la tâche réseau (prise sur le tas au démarrage) ; ce
// qu'il en reste au plus bas est affiché dans /etat.json (pile_reseau_libre).
// Mesuré le 08/12/2026 avec 16 Ko : 7 Ko utilisés au plus (connexions
// sécurisées comprises) → 12 Ko suffisent (5 Ko de marge) et rendent 4 Ko au
// tas, qui manquaient aux connexions depuis l'ajout des 6 messages.
static const uint32_t TAILLE_PILE_RESEAU = 12288;
TaskHandle_t tacheReseauPoignee = nullptr;
// v1.18 : les connexions sécurisées (~45 Ko) et le décodeur d'images (24 Ko,
// pris à l'ouverture) ne tiennent pas ensemble en mémoire : ils se passent le
// relais. La tâche réseau attend qu'aucune image ne soit ouverte (donnees.h) ;
// pendant une mise à jour, la séquence n'ouvre pas de nouvelle image : l'écran
// en cours reste un peu plus longtemps (sequence.h).
volatile bool decodeurOccupe = false;     // images.h
volatile bool connexionsEnCours = false;  // donnees.h
// v1.23 : une mise à jour ATTEND le décodeur. Un GIF de fond (Bourse II,
// compte à rebours) le garde tout l'écran (10 actions × 10 s = 100 s, plus
// l'écran Images juste après) : au-delà de 90 s, la mise à jour partait quand
// même et la connexion échouait (« SSL - Memory allocation failed », 83 sur
// 3950 en 12 h le 16/12/2026). Correctifs : le fond de la Bourse II est FIXE
// (première image d'un GIF, décodeur rendu aussitôt) ; celui d'un compte à
// rebours se fige sur son image en cours le temps des connexions, puis repart.
// Puis (18/12) : une image ne s'ouvre JAMAIS pendant une mise à jour (avant :
// l'écran Images s'ouvrait après 20 s d'attente → rafales d'échecs), et le
// décodeur passe d'un cœur à l'autre sous verrou (verrouRelais, course entre
// les deux cœurs) : voir images.h, ouvrirImage, et le compteur images_repoussees.
// Écran Images sauté → rattrapé en fin de tour (sequence.h).
// La 1.23 ajoute aussi 6 animations des cours, combinables (ecrans.h), qui ne
// réservent aucune mémoire : la page est seulement redessinée plus souvent.
volatile bool connexionDemandee = false;   // donnees.h
volatile uint32_t demandeMillis = 0;       // donnees.h : début de cette demande
// v1.23 (19/12) : verrou entre les deux cœurs pour passer le décodeur de la
// séquence (cœur 1) aux connexions (cœur 0) sans qu'ils se croisent.
portMUX_TYPE verrouRelais = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t finConnexionsMillis = 0;  // donnees.h : dernière fin de mise à jour
uint32_t nbFondsFiges = 0;                  // diagnostic (/etat.json)
uint32_t nbImagesRepoussees = 0;            // v1.23 : ouvertures repoussées par une mise à jour (/etat.json)
// v1.18 : relances automatiques d'une mise à jour qui n'avait pas démarré
// (compteur NVS lu au démarrage, avant sa remise à zéro ; voir pixel-fr.ino)
int relancesVues = 0;

// Heure locale, sans attente (v1.7.1). À la place de getLocalTime(&t, 0)
// d'Arduino, qui échoue au hasard quand la milliseconde change entre ses deux
// lectures internes (~1 appel sur 500) : les horloges animées, redessinées
// 40 fois par seconde, montraient alors l'horloge classique pendant une image.
inline bool heureLocale(struct tm &t) {
  time_t maintenant = time(nullptr);
  if (maintenant < 1600000000) return false;  // pas encore à l'heure (NTP)
  localtime_r(&maintenant, &t);
  return true;
}

// Diagnostic (v1.9) : ce que faisait la boucle principale, gardé en mémoire
// RTC, qui survit au redémarrage forcé par le chien de garde (boucle bloquée
// plus de 30 s). Affiché ensuite sur la page (État de l'appareil).
RTC_NOINIT_ATTR char etapeBoucle[64];
inline void noterEtape(const char *e) { strlcpy(etapeBoucle, e, sizeof etapeBoucle); }

// Redémarrage (v1.9). esp_restart() arme le chien de garde RTC pour 1 s le
// temps de redémarrer ; si le chargeur de démarrage d'origine (GeekMagic) ne
// le réarme pas, la vérification d'un firmware tout juste installé (1,2 Mo)
// peut dépasser cette seconde : redémarrage forcé (cause « chien de garde »),
// nouveau firmware jugé défaillant, retour à l'ancien (constaté 2 fois sur 5
// le 23/11/2026, et sans doute les « retours seuls » des 1.3.1 et 1.4).
// Ici : remise à zéro matérielle directe, celle qu'utilise le gestionnaire de
// plantage d'ESP-IDF, sans ce délai d'une seconde.
#include "esp_private/system_internal.h"
[[noreturn]] inline void redemarrer() {
  delay(100);
  esp_restart_noos_dig();
}

// Copie la toile sur l'écran (double tampon : pas de scintillement).
void afficherToile() {
  if (!ecranOk) return;
  ecran->drawRGBBitmap(0, 0, toile->getBuffer(), LARGEUR, HAUTEUR);
  ecran->flipDMABuffer();
}

// Définies dans les autres fichiers, utilisées par la page web.
void passerEcranSuivant();
const char *nomEcranAffiche();
void commencerSequence();
void appliquerLuminosite();
void appliquerHeure();
void appliquerFuseau();
void apercuLuminosite(int pct);
uint8_t luminositeActuelle();
bool apercuEnCours();
bool estLaNuit();
