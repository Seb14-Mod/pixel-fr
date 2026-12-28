// WiFi (v1.8, v1.12). Réseaux essayés au démarrage, dans l'ordre :
//  1. le réseau choisi sur la page web (onglet Réseau, mémoire NVS) ;
//  2. le réseau d'origine (secrets.h, FACULTATIF depuis la v1.12 : absent du
//     code publié) ;
//  3. (v1.12) le réseau qu'utilisait le firmware GeekMagic, resté dans la
//     mémoire de fichiers : un écran passé de GeekMagic à pixel-fr retrouve
//     ainsi sa box tout seul.
//  Sinon : point d'accès « Pixel-XXXX » (mot de passe propre à chaque écran,
//  affiché sur la matrice) avec page de configuration qui s'ouvre toute seule
//  sur le téléphone (portail captif), tout en réessayant les réseaux connus ;
//  il s'éteint dès que le WiFi revient.
// Le mot de passe n'est jamais renvoyé par la page web.
#pragma once
#include <Preferences.h>
#include <LittleFS.h>
#include <DNSServer.h>

// v1.12 : secrets.h facultatif (le code publié ne l'a pas).
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#define WIFI_MDP ""
#endif

struct ReseauWifi { char ssid[33]; char mdp[65]; };
ReseauWifi reseauEnregistre = {"", ""};
bool reseauEnregistrePresent = false;
char wifiSource[12] = "";    // « page », « origine », « geekmagic » ou « secours »
char wifiEchec[33] = "";     // réseau choisi qui n'a pas répondu au dernier démarrage
char wifiGeekMagic[33] = ""; // v1.12 : nom du réseau trouvé dans les réglages GeekMagic

// Réseaux connus, dans l'ordre d'essai (v1.12).
static const int MAX_CANDIDATS = 3;
struct Candidat { ReseauWifi r; const char *source; };
Candidat candidats[MAX_CANDIDATS];
int nbCandidats = 0;

void ajouterCandidat(const char *ssid, const char *mdp, const char *source) {
  if (!ssid[0] || nbCandidats >= MAX_CANDIDATS) return;
  for (int i = 0; i < nbCandidats; i++)  // même réseau déjà dans la liste
    if (!strcmp(candidats[i].r.ssid, ssid) && !strcmp(candidats[i].r.mdp, mdp)) return;
  Candidat &c = candidats[nbCandidats++];
  strlcpy(c.r.ssid, ssid, sizeof c.r.ssid);
  strlcpy(c.r.mdp, mdp, sizeof c.r.mdp);
  c.source = source;
}

void chargerReseauEnregistre() {
  reseauEnregistrePresent = false;
  Preferences p;
  if (!p.begin("pixelfr", true)) return;
  String s = p.getString("wifi_ssid", ""), m = p.getString("wifi_mdp", "");
  p.end();
  if (s.length() == 0 || s.length() > 32 || m.length() > 64) return;
  strlcpy(reseauEnregistre.ssid, s.c_str(), sizeof reseauEnregistre.ssid);
  strlcpy(reseauEnregistre.mdp, m.c_str(), sizeof reseauEnregistre.mdp);
  reseauEnregistrePresent = true;
}

bool enregistrerReseau(const char *ssid, const char *mdp) {
  Preferences p;
  if (!p.begin("pixelfr", false)) return false;
  bool ok = p.putString("wifi_ssid", ssid) > 0;
  p.putString("wifi_mdp", mdp);
  p.putBool("montrer_ip", true);  // v1.12 : l'adresse défilera sur l'écran une fois connecté
  p.end();
  return ok;
}

void oublierReseau() {
  Preferences p;
  if (!p.begin("pixelfr", false)) return;
  p.remove("wifi_ssid");
  p.remove("wifi_mdp");
  p.end();
}

// v1.12 : réseau du firmware GeekMagic (fichier /.sys/config.json de la mémoire
// de fichiers : « a » = nom du réseau, « p » = mot de passe). Lu seulement.
bool lireWifiGeekMagic(ReseauWifi &r) {
  static const char *const CHEMIN = "/.sys/config.json";
  if (!systemeFichiersOk || !LittleFS.exists(CHEMIN)) return false;
  File f = LittleFS.open(CHEMIN, "r");
  if (!f) return false;
  bool ok = false;
  if (!f.isDirectory() && f.size() < 4096) {
    JsonDocument filtre;
    filtre["a"] = true;
    filtre["p"] = true;
    JsonDocument d;
    if (!deserializeJson(d, f, DeserializationOption::Filter(filtre))) {
      const char *s = d["a"] | "";
      const char *m = d["p"] | "";
      if (s[0] && strlen(s) <= 32 && strlen(m) <= 64) {
        strlcpy(r.ssid, s, sizeof r.ssid);
        strlcpy(r.mdp, m, sizeof r.mdp);
        ok = true;
      }
    }
  }
  f.close();
  return ok;
}

bool essayerReseau(const char *ssid, const char *mdp, uint32_t delaiMs) {
  WiFi.disconnect(false, false);
  delay(100);
  WiFi.begin(ssid, mdp);
  uint32_t debut = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - debut < delaiMs) delay(250);
  return WiFi.status() == WL_CONNECTED;
}

// Nom « pixel-fr.local » (mDNS) : essayé en 1.12 puis RETIRÉ. Le service
// prenait ~12 Ko de mémoire et les connexions sécurisées des cours
// échouaient de nouveau (21 échecs en 7 min ; sans lui, 45 réussites et 0
// échec, 118 Ko libres, mesuré le 25/11/2026). L'écran
// donne son nom « pixel-fr » à la box (setHostname), et son adresse défile
// après un changement de réseau.
void demarrerMdns() {}

// --- Point d'accès de configuration (v1.12) --------------------------------
// Nom « Pixel-XXXX » (fin de l'adresse MAC) et mot de passe de 8 chiffres tiré
// au hasard une fois pour toutes, gardé dans l'appareil et affiché sur l'écran
// (avant : « Pixel-Secours » / mot de passe fixe, public une fois le code publié).
char nomPointAcces[16] = "";
char codePointAcces[12] = "";
DNSServer dns;
uint32_t finEssaiPointAcces = 0;  // diagnostic : point d'accès allumé exprès jusqu'à… (millis)

void preparerPointAcces() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(nomPointAcces, sizeof nomPointAcces, "Pixel-%02X%02X", mac[4], mac[5]);
  Preferences p;
  String code;
  if (p.begin("pixelfr", false)) {
    code = p.getString("ap_code", "");
    if (code.length() != 8) {
      char c[12];
      snprintf(c, sizeof c, "%08lu", (unsigned long)(esp_random() % 100000000UL));  // radio allumée : vrai hasard
      p.putString("ap_code", c);
      code = c;
    }
    p.end();
  }
  strlcpy(codePointAcces, code.length() == 8 ? code.c_str() : "pixelfr0", sizeof codePointAcces);
}

void allumerPointAcces() {
  if (!nomPointAcces[0]) preparerPointAcces();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(nomPointAcces, codePointAcces);
  // Portail captif : toutes les adresses demandées mènent à l'écran, et le
  // téléphone ouvre tout seul la page de configuration.
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  modeSecours = true;
}

void eteindrePointAcces() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  modeSecours = false;
  finEssaiPointAcces = 0;
}

// --- Surveillance du WiFi (v1.23) ------------------------------------------
// Le cœur ESP32 ne se reconnecte pas toujours seul : si la box annonce son
// départ (code 8), il considère la coupure comme voulue et n'essaie plus. Le
// 25/12/2026 vers 4 h, la box a relancé son WiFi et l'écran est resté hors
// ligne jusqu'à ce qu'on le débranche. Ici : 15 s sans WiFi → nouvelle
// connexion, puis toutes les 30 s, sans limite, sur les réseaux connus (celui
// qui marchait d'abord). L'écran continue d'afficher l'heure pendant ce temps.
// Second cas : WiFi « connecté » mais plus aucune réponse (10 min et au moins
// 5 échecs depuis la dernière réussite) → on se reconnecte aussi.
static const uint32_t WIFI_PERDU_MS = 15000, WIFI_ESSAI_MS = 30000, WIFI_MUET_MS = 600000;
extern uint32_t nbReussitesHttps, nbEchecsHttps;  // donnees.h
int indexReseau = 0;                      // réseau qui marchait en dernier
uint32_t wifiPerduDepuis = 0, dernierEssaiWifi = 0;
int essaisWifi = 0, indexEssaye = 0;
uint32_t reussitesVues = 0, echecsVus = 0, derniereReussiteMillis = 0;
// Diagnostic (/etat.json) : écrits par la tâche des évènements WiFi.
volatile uint32_t nbCoupuresWifi = 0, nbRelancesWifi = 0, dureeCoupureWifi = 0;
volatile int raisonCoupureWifi = 0;       // première raison de la dernière coupure (code ESP-IDF)
volatile bool wifiEtaitConnecte = false;

void noterCoupuresWifi() {
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    if (!wifiEtaitConnecte) return;       // les essais ratés suivants ne comptent pas
    wifiEtaitConnecte = false;
    nbCoupuresWifi++;
    raisonCoupureWifi = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) { wifiEtaitConnecte = true; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
}

void relancerWifi(int i) {
  dernierEssaiWifi = millis();
  nbRelancesWifi++;
  WiFi.disconnect(false, false);
  WiFi.begin(candidats[i].r.ssid, candidats[i].r.mdp);
}

void surveillerWifi() {
  if (modeSecours || nbCandidats == 0) return;  // point d'accès : voir gererReseauSecours
  uint32_t t = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (wifiPerduDepuis) {
      dureeCoupureWifi = (t - wifiPerduDepuis) / 1000;
      if (essaisWifi > 0) {
        indexReseau = indexEssaye;
        strlcpy(wifiSource, candidats[indexReseau].source, sizeof wifiSource);
      }
      wifiPerduDepuis = 0;
      essaisWifi = 0;
      derniereReussiteMillis = t;
      echecsVus = nbEchecsHttps;
    }
    if (nbReussitesHttps != reussitesVues || !derniereReussiteMillis) {
      reussitesVues = nbReussitesHttps;
      echecsVus = nbEchecsHttps;
      derniereReussiteMillis = t | 1;
    } else if (t - derniereReussiteMillis > WIFI_MUET_MS && nbEchecsHttps - echecsVus >= 5) {
      derniereReussiteMillis = t | 1;     // prochain essai dans 10 min au plus tôt
      echecsVus = nbEchecsHttps;
      relancerWifi(indexReseau);
    }
    return;
  }
  if (!wifiPerduDepuis) { wifiPerduDepuis = t | 1; return; }
  if (t - wifiPerduDepuis < WIFI_PERDU_MS || WiFi.scanComplete() == WIFI_SCAN_RUNNING) return;
  if (essaisWifi && t - dernierEssaiWifi < WIFI_ESSAI_MS) return;
  // Trois essais sur le réseau qui marchait, un sur un autre, et ainsi de suite.
  indexEssaye = indexReseau;
  if (essaisWifi % 4 == 3 && nbCandidats > 1)
    indexEssaye = (indexReseau + 1 + (essaisWifi / 4) % (nbCandidats - 1)) % nbCandidats;
  essaisWifi++;
  relancerWifi(indexEssaye);
}

void connecterWifi() {
  noterCoupuresWifi();  // v1.23
  WiFi.persistent(false);  // ne pas réécrire le WiFi mémorisé par le système
  WiFi.setHostname("pixel-fr");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  chargerReseauEnregistre();
  nbCandidats = 0;
  if (reseauEnregistrePresent) ajouterCandidat(reseauEnregistre.ssid, reseauEnregistre.mdp, "page");
  ajouterCandidat(WIFI_SSID, WIFI_MDP, "origine");
  ReseauWifi g;
  if (lireWifiGeekMagic(g)) {
    strlcpy(wifiGeekMagic, g.ssid, sizeof wifiGeekMagic);
    ajouterCandidat(g.ssid, g.mdp, "geekmagic");
  }
  for (int i = 0; i < nbCandidats; i++) {
    // le premier a 20 s (30 s s'il est seul), les suivants 15 s
    uint32_t delai = i ? 15000 : (nbCandidats == 1 ? 30000 : 20000);
    if (essayerReseau(candidats[i].r.ssid, candidats[i].r.mdp, delai)) {
      strlcpy(wifiSource, candidats[i].source, sizeof wifiSource);
      indexReseau = i;  // v1.23 : surveillerWifi
      demarrerMdns();
      return;
    }
    if (i == 0 && reseauEnregistrePresent) strlcpy(wifiEchec, reseauEnregistre.ssid, sizeof wifiEchec);
  }
  strlcpy(wifiSource, "secours", sizeof wifiSource);
  allumerPointAcces();
}

// Point d'accès actif : répond au portail captif et réessaie les réseaux
// connus à tour de rôle toutes les 30 s ; dès que le WiFi tient depuis 10 s,
// le point d'accès s'éteint (v1.7).
uint32_t wifiStableDepuis = 0, dernierEssaiSecours = 0;
int indexEssai = -1;

void gererReseauSecours() {
  if (!modeSecours) return;
  dns.processNextRequest();
  if (WiFi.status() != WL_CONNECTED) {
    wifiStableDepuis = 0;
    // v1.12 : rien à réessayer (premier démarrage), ou un téléphone est sur le
    // point d'accès (chaque essai fait changer la radio de canal et le couperait).
    if (nbCandidats == 0 || WiFi.softAPgetStationNum() > 0 || WiFi.scanComplete() == WIFI_SCAN_RUNNING) return;
    if (millis() - dernierEssaiSecours > 30000) {
      dernierEssaiSecours = millis();
      indexEssai = (indexEssai + 1) % nbCandidats;
      WiFi.disconnect(false, false);
      WiFi.begin(candidats[indexEssai].r.ssid, candidats[indexEssai].r.mdp);
    }
    return;
  }
  if (finEssaiPointAcces && (int32_t)(millis() - finEssaiPointAcces) < 0) return;  // essai demandé en cours
  if (!wifiStableDepuis) wifiStableDepuis = millis() | 1;
  if (millis() - wifiStableDepuis < 10000) return;  // connexion stable depuis 10 s
  if (!strcmp(wifiSource, "secours")) {
    strlcpy(wifiSource, "origine", sizeof wifiSource);
    for (int i = 0; i < nbCandidats; i++)
      if (WiFi.SSID() == candidats[i].r.ssid) { strlcpy(wifiSource, candidats[i].source, sizeof wifiSource); break; }
  }
  eteindrePointAcces();
  demarrerMdns();
}
