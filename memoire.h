// Mesure de la mémoire (v1.23) : la vraie marge, et un journal des manques.
//
// ESP.getFreeHeap() et ses voisines comptent aussi ~45 Ko d'IRAM, utilisable
// par mots de 32 bits seulement : ni les connexions sécurisées, ni les images
// ne peuvent s'en servir. La mémoire UTILE est celle marquée MALLOC_CAP_8BIT.
//
// Chaque réservation refusée est notée au moment même où elle échoue (rappel
// du système) : heure, taille demandée, mémoire utile, tâche, écran, page web
// servie peu avant. Lu par GET /memoire.json ; perdu au redémarrage.
#pragma once
#include "commun.h"
#include "reserve.h"
#include <esp_heap_caps.h>
#include <esp_wifi.h>
#include <time.h>

static const uint32_t MEMOIRE_UTILE = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;

extern uint32_t nbReussitesHttps, nbEchecsHttps;  // donnees.h

struct ManqueMemoire {
  uint32_t instant;    // millis()
  uint32_t heure;      // secondes depuis 1970 (0 tant que l'heure n'est pas connue)
  uint32_t taille;     // octets demandés
  uint32_t libre;      // mémoire utile à cet instant
  uint32_t bloc;       // plus grand bloc utile
  uint32_t ageWeb;     // ms depuis la dernière page web servie (0xFFFFFFFF = jamais)
  uint16_t fois;       // refus identiques regroupés (même tâche, moins de 2 s)
  int16_t page;
  bool connexions, decodeur, demande;
  char tache[12];
  char ecran[20];
  char web[24];
};

static const int NB_MANQUES = 12;
RTC_DATA_ATTR ManqueMemoire manques[NB_MANQUES];  // mémoire RTC : ne prend rien au tas
volatile uint32_t nbManques = 0;                  // total ; les 12 derniers groupes sont gardés
uint32_t nbGroupesManques = 0;
portMUX_TYPE verrouManques = portMUX_INITIALIZER_UNLOCKED;

// Tenus à jour par la boucle principale (pixel-fr.ino).
const char *volatile ecranEnCours = "";
volatile int pageEnCours = 0;
volatile uint32_t dernierWebMillis = 0;
char dernierWeb[24] = "";

// Plus petit bloc utile vu juste avant une connexion sécurisée (il lui en faut
// deux de ~17 Ko) : la marge réelle, même quand rien n'échoue.
uint32_t blocMinAvantConnexion = 0xFFFFFFFF, libreMinAvantConnexion = 0xFFFFFFFF;

// Appelé par le système à chaque réservation refusée, dans la tâche fautive :
// rien ici ne doit réserver de mémoire ni attendre.
void noterManque(size_t taille, uint32_t, const char *) {
  if (xPortInIsrContext()) { nbManques++; return; }
  uint32_t maintenant = millis();
  uint32_t libre = heap_caps_get_free_size(MEMOIRE_UTILE), bloc = heap_caps_get_largest_free_block(MEMOIRE_UTILE);
  const char *tache = xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED ? "" : pcTaskGetName(nullptr);
  time_t heure = time(nullptr);
  portENTER_CRITICAL(&verrouManques);
  nbManques++;
  ManqueMemoire *m = nbGroupesManques ? &manques[(nbGroupesManques - 1) % NB_MANQUES] : nullptr;
  if (m && maintenant - m->instant < 2000 && !strncmp(m->tache, tache, sizeof m->tache - 1)) {
    m->fois++;
  } else {
    m = &manques[nbGroupesManques++ % NB_MANQUES];
    m->instant = maintenant;
    m->heure = heure > 1600000000 ? (uint32_t)heure : 0;
    m->taille = taille;
    m->libre = libre;
    m->bloc = bloc;
    m->ageWeb = dernierWebMillis ? maintenant - dernierWebMillis : 0xFFFFFFFF;
    m->fois = 1;
    m->page = pageEnCours;
    m->connexions = connexionsEnCours;
    m->decodeur = decodeurOccupe;
    m->demande = connexionDemandee;
    strlcpy(m->tache, tache, sizeof m->tache);
    strlcpy(m->ecran, ecranEnCours, sizeof m->ecran);
    strlcpy(m->web, dernierWeb, sizeof m->web);
  }
  portEXIT_CRITICAL(&verrouManques);
}

void surveillerMemoire() { heap_caps_register_failed_alloc_callback(noterManque); }

// Juste avant une connexion sécurisée (tâche réseau, donnees.h).
void mesurerMarge() {
  uint32_t bloc = heap_caps_get_largest_free_block(MEMOIRE_UTILE), libre = heap_caps_get_free_size(MEMOIRE_UTILE);
  if (bloc < blocMinAvantConnexion) blocMinAvantConnexion = bloc;
  if (libre < libreMinAvantConnexion) libreMinAvantConnexion = libre;
}

// Plafond des paquets WiFi reçus en attente (v1.23). Le cœur ESP32 en autorise
// 32, de 2308 octets : jusqu'à ~74 Ko. Une rafale pendant une connexion
// sécurisée (~45 Ko) vidait la mémoire (relevé le 23/12/2026, 4 s après un
// démarrage : tâche « wifi » refusée 8 fois, puis « BIGNUM - Memory allocation
// failed »). Un paquet en trop est perdu, puis renvoyé par l'expéditeur.
// Le cœur fixe cette valeur lui-même : build_opt.h (lu par la compilation)
// renomme esp_wifi_init dans tout le code, et mène ici.
// 12 : 32 échoue sous des rafales (5 connexions sur 82) ; 10 et 16 tiennent,
// mais 16 ne laissait que 7 Ko au plus bas.
static const int TAMPONS_WIFI_MAX = 12;
int tamponsWifi = 0;  // valeur réellement acceptée, donnée par /memoire.json
#ifndef esp_wifi_init
#error "build_opt.h manque : le plafond des paquets WiFi ne serait pas appliqué"
#endif
#undef esp_wifi_init
extern "C" esp_err_t esp_wifi_init(const wifi_init_config_t *config);  // la vraie
extern "C" esp_err_t initialiserWifiPlafonne(const wifi_init_config_t *config) {
  wifi_init_config_t c = *config;
  if (c.dynamic_rx_buf_num > TAMPONS_WIFI_MAX) c.dynamic_rx_buf_num = TAMPONS_WIFI_MAX;
  esp_err_t e = esp_wifi_init(&c);
  if (e == ESP_OK) tamponsWifi = c.dynamic_rx_buf_num;
  return e;
}

String jsonMemoire() {
  char t[360];
  String j;
  j.reserve(900);
  snprintf(t, sizeof t,
           "{\"utile_libre\":%u,\"utile_bloc\":%u,\"utile_min\":%u,\"avant_connexion\":{\"libre_min\":%u,\"bloc_min\":%u},"
           "\"tampons_wifi\":%d,\"tls_reserve\":%u,\"tls_tas\":%u,\"en_marche_s\":%lu,\"https\":{\"reussies\":%u,\"echecs\":%u},\"manques\":%u,\"journal\":[",
           (unsigned)heap_caps_get_free_size(MEMOIRE_UTILE), (unsigned)heap_caps_get_largest_free_block(MEMOIRE_UTILE),
           (unsigned)heap_caps_get_minimum_free_size(MEMOIRE_UTILE), (unsigned)libreMinAvantConnexion,
           (unsigned)blocMinAvantConnexion, tamponsWifi, (unsigned)nbTamponsReserve, (unsigned)nbTamponsTas, (unsigned long)(millis() / 1000), (unsigned)nbReussitesHttps,
           (unsigned)nbEchecsHttps, (unsigned)nbManques);
  j += t;
  uint32_t fin = nbGroupesManques, debut = fin > (uint32_t)NB_MANQUES ? fin - NB_MANQUES : 0;
  for (uint32_t i = debut; i < fin; i++) {
    ManqueMemoire m;
    portENTER_CRITICAL(&verrouManques);
    m = manques[i % NB_MANQUES];
    portEXIT_CRITICAL(&verrouManques);
    snprintf(t, sizeof t,
             "%s{\"heure\":%u,\"marche_s\":%u,\"taille\":%u,\"fois\":%u,\"libre\":%u,\"bloc\":%u,\"tache\":\"%s\","
             "\"ecran\":\"%s\",\"page\":%d,\"connexions\":%d,\"demande\":%d,\"decodeur\":%d,\"web\":\"%s\",\"web_ms\":%d}",
             i > debut ? "," : "", (unsigned)m.heure, (unsigned)(m.instant / 1000), (unsigned)m.taille, m.fois,
             (unsigned)m.libre, (unsigned)m.bloc, m.tache, m.ecran, m.page, m.connexions, m.demande, m.decodeur,
             m.web, m.ageWeb == 0xFFFFFFFF ? -1 : (int)m.ageWeb);
    j += t;
  }
  j += "]}";
  return j;
}
