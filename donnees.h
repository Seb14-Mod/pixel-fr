// Données venues d'Internet : météo (Open-Meteo) et bourse (Yahoo Finance).
// Récupérées par une tâche de fond sur le cœur 0 ; l'affichage (cœur 1) en
// lit une copie protégée par « verrou ». En cas d'échec, on garde les
// dernières valeurs connues.
#pragma once
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

struct JourPrevu {
  char date[11];  // AAAA-MM-JJ
  int code;
  float tmax, tmin;
};

struct Meteo {
  bool ok = false;
  uint32_t majMillis = 0;
  float temperature = 0, ressenti = 0, vent = 0;
  int humidite = 0, pression = 0, ventDirection = 0, code = 0;
  char lever[6] = "", coucher[6] = "";
  JourPrevu jours[4];
  // v1.7 : pluie des 2 prochaines heures, par quart d'heure (mm par 15 min),
  // à partir du quart d'heure en cours (heure locale « pluieDebut »).
  float pluie15[8] = {0};
  uint8_t nbPluie = 0;
  time_t pluieDebut = 0;
};

struct Actif {
  bool ok = false;
  bool tente = false;    // une recherche a eu lieu (sert à afficher « introuvable »)
  char nom[24] = "";
  float prix = 0;        // dans la devise d'affichage (déjà convertie si besoin)
  float variation = 0;   // en %
  char unite[4] = "";    // « € », « $ » ou vide
  bool converti = false; // prix converti en euros depuis une autre devise
  char deviseOrigine[4] = "";
  bool paireDevises = false;  // v1.15 : « …=X » (dollar/euro…) : variation à 2 décimales
  // Courbe de la journée (devise d'origine : seule la forme compte) et clôture
  // de la veille, tracée en pointillés comme référence.
  float courbe[64];
  uint8_t nbCourbe = 0;
  float veille = 0;
};

Meteo meteo;
Actif actifs[MAX_ACTIONS];
uint32_t bourseMajMillis = 0;
// Tableau fixe (pas de String) : écrit par la tâche réseau, lu par la page
// web sur l'autre cœur, sans allocation mémoire concurrente.
char derniereErreur[96] = "";
uint32_t nbReussitesHttps = 0, nbEchecsHttps = 0;  // v1.9 : diagnostic (/etat.json)

bool copierMeteo(Meteo &m) {
  xSemaphoreTake(verrou, portMAX_DELAY);
  m = meteo;
  xSemaphoreGive(verrou);
  return m.ok;
}

bool copierActif(int i, Actif &a) {
  if (i < 0 || i >= reglages.nbActions) { a = Actif(); return false; }
  xSemaphoreTake(verrou, portMAX_DELAY);
  a = actifs[i];
  xSemaphoreGive(verrou);
  return a.ok;
}

// Appelée (cœur 1) quand les réglages changent : nouvelles valeurs, données
// périmées effacées, et la tâche réseau recharge tout de suite.
// Depuis la v1.4, les cours ne sont rechargés que si la liste d'actions change
// (changer le message ou un compte à rebours ne relance pas tout).
void appliquerReglages(const Reglages &nouveaux) {
  bool villeChangee = strcmp(nouveaux.latitude, reglages.latitude) != 0 ||
                      strcmp(nouveaux.longitude, reglages.longitude) != 0 ||
                      nouveaux.uniteTemperature != reglages.uniteTemperature ||  // unités : météo à recharger
                      nouveaux.uniteVent != reglages.uniteVent ||
                      strcmp(nouveaux.fuseau, reglages.fuseau) != 0;  // v1.8 : heures du soleil
  bool actionsChangees = nouveaux.nbActions != reglages.nbActions ||
                         nouveaux.boursePeriode != reglages.boursePeriode ||  // v1.8 : autre courbe
                         nouveaux.langue != reglages.langue ||                // v1.10 : noms (OR / GOLD…)
                         nouveaux.devise != reglages.devise;                  // v1.11 : autre conversion
  langue = nouveaux.langue;
  for (int i = 0; i < nouveaux.nbActions && !actionsChangees; i++)
    actionsChangees = strcmp(nouveaux.actions[i], reglages.actions[i]) != 0;
  xSemaphoreTake(verrou, portMAX_DELAY);
  reglages = nouveaux;
  if (actionsChangees) for (int i = 0; i < MAX_ACTIONS; i++) actifs[i] = Actif();
  if (villeChangee) meteo = Meteo();
  if (villeChangee || actionsChangees) versionReglages++;
  xSemaphoreGive(verrou);
}

// --- HTTP ---------------------------------------------------------------

// Connexion sécurisée réutilisable (v1.9). Avant, chaque cours ouvrait sa
// propre connexion (≈ 14 « poignées de main » TLS par mise à jour) : la
// mémoire se morcelait au fil des connexions, au point que les 4 derniers
// cours échouaient (HTTP -1) avec la 1.9, qui a 6 Ko de moins de libre.
// Désormais, tous les cours d'une mise à jour passent par UNE connexion à
// Yahoo, gardée ouverte le temps de la mise à jour (HTTP keep-alive).
// v1.22 : contournement d'un défaut du cœur ESP32 2.0.14 (ssl_client.cpp,
// stop_ssl_socket) : après la fermeture d'une connexion sécurisée, tout son
// état est remis à ZÉRO, numéro de connexion compris (0 au lieu de -1). Le
// stop() suivant (HTTPClient::end, puis la destruction) fait alors close(0) :
// il ferme le FICHIER numéro 0 de l'appareil, quel qu'il soit. Le 11/12/2026,
// c'était l'image que la page web était en train d'envoyer (aperçu du fond
// Bourse II juste après un changement de langue) → lecture d'un fichier fermé
// → plantage (prouvé par le journal des fichiers : 2 close(0) par requête).
// Une connexion réseau n'a jamais le numéro 0 (lwIP commence à 48) : on remet
// -1 après chaque stop() et avant la destruction (qui rappelle stop()).
class ClientTls : public WiFiClientSecure {
 public:
  void stop() override {
    if (sslclient->socket == 0) sslclient->socket = -1;
    WiFiClientSecure::stop();
    sslclient->socket = -1;
  }
  ~ClientTls() { stop(); }  // ferme proprement ici : le stop() de la destruction ne fera plus rien
};

struct SessionHttps {
  ClientTls client;
  HTTPClient http;
  explicit SessionHttps(bool garderOuverte) {
    client.setInsecure();  // données publiques en lecture seule
    http.setReuse(garderOuverte);
    http.setConnectTimeout(8000);
    http.setTimeout(12000);
    http.setUserAgent("Mozilla/5.0 (pixel-fr)");
  }
};

String requeteHttps(const String &url, SessionHttps *session = nullptr) {
  if (!session) {  // requête isolée (météo) : connexion fermée à la fin
    SessionHttps seule(false);
    return requeteHttps(url, &seule);
  }
  // Attend qu'aucune image ne soit en cours d'envoi à la page web (20 s au plus).
  bool pris = verrouReseau && xSemaphoreTake(verrouReseau, pdMS_TO_TICKS(20000)) == pdTRUE;
  struct Rendre { bool p; ~Rendre() { if (p) xSemaphoreGive(verrouReseau); } } rendre{pris};
  HTTPClient &http = session->http;
  mesurerMarge();  // v1.23 (memoire.h)
  if (!http.begin(session->client, url)) return "";
  int code = http.GET();
  // Le corps est toujours lu, même en cas d'erreur (404…) : la connexion
  // reste propre pour la requête suivante. Erreur réseau : HTTPClient ferme.
  String corps = code > 0 ? http.getString() : "";
  if (code != 200) {
    char tls[48] = "";
    if (code < 0) session->client.lastError(tls, sizeof tls);  // v1.9 : cause précise (mémoire, refus…)
    snprintf(derniereErreur, sizeof derniereErreur, "HTTP %d %s %s", code, tls, url.substring(8, 44).c_str());
    nbEchecsHttps++;
    corps = "";
  } else {
    nbReussitesHttps++;
  }
  http.end();  // garde la connexion ouverte si la session est réutilisable
  return corps;
}

// Réponse JSON d'un cours (v1.17 : erreur de lecture du JSON comptée et notée).
// Essai du 08/12/2026 abandonné : lire la réponse AU FIL DE L'EAU (HTTP/1.0,
// ArduinoJson sur le flux, pour ne pas garder 4 à 8 Ko en mémoire) faisait
// caler la réception au milieu de la réponse (« IncompleteInput » après 4 à
// 7 Ko sur 8,6, plus rien pendant 12 s ; Yahoo envoie bien tout : 40/40 depuis
// le PC). La lecture par blocs (getString) n'a pas ce défaut ; la mémoire qui
// manquait aux connexions vient de la pile réseau ramenée à 12 Ko (commun.h).
bool requeteJson(const String &url, JsonDocument &doc, JsonDocument &filtre) {
  String corps = requeteHttps(url);
  if (corps.isEmpty()) return false;
  DeserializationError e = deserializeJson(doc, corps, DeserializationOption::Filter(filtre));
  if (!e) return true;
  snprintf(derniereErreur, sizeof derniereErreur, "JSON %s (%u o) %s", e.c_str(), corps.length(), url.substring(50, 66).c_str());
  nbReussitesHttps--;  // la connexion avait été comptée réussie
  nbEchecsHttps++;
  return false;
}

String encoderUrl(const char *s) {
  String r;
  for (; *s; s++) {
    char c = *s;
    if (isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_') {
      r += c;
    } else {
      char b[4];
      snprintf(b, sizeof b, "%%%02X", (unsigned char)c);
      r += b;
    }
  }
  return r;
}

// --- Météo --------------------------------------------------------------

bool majMeteo() {
  char lat[12], lon[12];
  xSemaphoreTake(verrou, portMAX_DELAY);
  strlcpy(lat, reglages.latitude, sizeof lat);
  strlcpy(lon, reglages.longitude, sizeof lon);
  int uniteTemperature = reglages.uniteTemperature, uniteVent = reglages.uniteVent;
  char fuseau[32];
  strlcpy(fuseau, reglages.fuseau, sizeof fuseau);
  uint32_t version = versionReglages;
  xSemaphoreGive(verrou);
  static const char *const VENT_OPEN_METEO[] = {"kmh", "ms", "mph"};
  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + lat +
               "&longitude=" + lon +
               "&temperature_unit=" + (uniteTemperature ? "fahrenheit" : "celsius") +
               "&wind_speed_unit=" + VENT_OPEN_METEO[uniteVent] +
               "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,"
               "pressure_msl,wind_speed_10m,wind_direction_10m"  // v1.8 : pression au niveau de la mer (baromètre)
               "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset"
               "&minutely_15=precipitation&forecast_minutely_15=8"
               "&timezone=" + encoderUrl(fuseau) + "&forecast_days=4";
  String corps = requeteHttps(url);
  if (corps.isEmpty()) return false;
  JsonDocument doc;
  if (deserializeJson(doc, corps)) { strlcpy(derniereErreur, "météo : JSON illisible", sizeof derniereErreur); return false; }

  Meteo m;
  JsonObject c = doc["current"];
  m.temperature = c["temperature_2m"] | 0.0f;
  m.ressenti = c["apparent_temperature"] | 0.0f;
  m.humidite = c["relative_humidity_2m"] | 0;
  m.code = c["weather_code"] | 0;
  m.pression = (int)roundf(c["pressure_msl"] | 0.0f);
  m.vent = c["wind_speed_10m"] | 0.0f;
  m.ventDirection = c["wind_direction_10m"] | 0;
  JsonObject d = doc["daily"];
  const char *lever = d["sunrise"][0] | "";
  const char *coucher = d["sunset"][0] | "";
  if (strlen(lever) >= 16) strlcpy(m.lever, lever + 11, sizeof m.lever);
  if (strlen(coucher) >= 16) strlcpy(m.coucher, coucher + 11, sizeof m.coucher);
  for (int i = 0; i < 4; i++) {
    strlcpy(m.jours[i].date, d["time"][i] | "", sizeof m.jours[i].date);
    m.jours[i].code = d["weather_code"][i] | 0;
    m.jours[i].tmax = d["temperature_2m_max"][i] | 0.0f;
    m.jours[i].tmin = d["temperature_2m_min"][i] | 0.0f;
  }
  JsonObject q = doc["minutely_15"];
  const char *debut = q["time"][0] | "";  // « 2026-11-22T18:45 », heure locale
  if (strlen(debut) >= 16) {
    struct tm t = {};
    t.tm_year = atoi(debut) - 1900;
    t.tm_mon = atoi(debut + 5) - 1;
    t.tm_mday = atoi(debut + 8);
    t.tm_hour = atoi(debut + 11);
    t.tm_min = atoi(debut + 14);
    t.tm_isdst = -1;
    m.pluieDebut = mktime(&t);
    JsonArray p = q["precipitation"];
    for (JsonVariant v : p) {
      if (m.nbPluie >= 8) break;
      m.pluie15[m.nbPluie++] = v | 0.0f;
    }
  }
  m.ok = true;
  m.majMillis = millis();

  xSemaphoreTake(verrou, portMAX_DELAY);
  if (version == versionReglages) meteo = m;  // sinon la ville a changé entre-temps
  xSemaphoreGive(verrou);
  return true;
}

// --- Bourse -------------------------------------------------------------

struct Marque { const char *code; const char *nom; const char *nomEn; };  // nomEn vide = même nom (v1.10)
static const Marque MARQUES[] = {
  {"SPX.DE", "SPACEX", ""}, {"SPX.F", "SPACEX", ""}, {"SPCX", "SPACEX", ""}, {"YDX.DE", "NEBIUS", ""},
  {"ESE.PA", "S&P 500", ""}, {"CW8.PA", "MSCI WORLD", ""}, {"ABEA.DE", "GOOGLE", ""}, {"FB2A.DE", "META", ""},
  {"GC=F", "OR", "GOLD"}, {"SI=F", "ARGENT", "SILVER"}, {"CL=F", "PÉTROLE", "CRUDE OIL"}, {"BZ=F", "BRENT", ""},
  {"NG=F", "GAZ", "NAT. GAS"},
  {"^FCHI", "CAC 40", ""}, {"^GDAXI", "DAX", ""}, {"^GSPC", "S&P 500", ""}, {"^IXIC", "NASDAQ", ""},
  {"^DJI", "DOW JONES", ""}, {"^STOXX50E", "EURO STOXX", ""}, {"BTC-EUR", "BITCOIN", ""}, {"ETH-EUR", "ETHEREUM", ""}};

// Nom lisible : table de marques, paire de devises, sinon nom Yahoo nettoyé
// (majuscules sans accents, sans « Inc », « SE », « S.A. »…).
void nomAffichage(const char *code, const char *nomYahoo, char *sortie, size_t taille) {
  for (const Marque &m : MARQUES) {
    if (strcasecmp(m.code, code) == 0) { strlcpy(sortie, langue && m.nomEn[0] ? m.nomEn : m.nom, taille); return; }
  }
  size_t lg = strlen(code);
  if (lg == 8 && strcmp(code + 6, "=X") == 0) {  // ex. USDCNY=X → USD→CNY
    snprintf(sortie, taille, "%.3s→%.3s", code, code + 3);
    return;
  }
  String s;
  const char *p = nomYahoo;
  while (*p) {
    uint32_t u = lireUtf8(p);
    char c;
    if (u < 0x80) c = (char)u;
    else if (u == 0xE9 || u == 0xE8 || u == 0xEA || u == 0xEB || u == 0xC9 || u == 0xC8) c = 'E';
    else if (u == 0xE0 || u == 0xE2 || u == 0xE4 || u == 0xC0) c = 'A';
    else if (u == 0xE7 || u == 0xC7) c = 'C';
    else if (u == 0xEE || u == 0xEF) c = 'I';
    else if (u == 0xF4 || u == 0xF6) c = 'O';
    else if (u == 0xF9 || u == 0xFB || u == 0xFC) c = 'U';
    else c = ' ';
    if (c == '.') continue;
    if (c == ',') c = ' ';
    s += (char)toupper((unsigned char)c);
  }
  while (s.indexOf("  ") >= 0) s.replace("  ", " ");
  s.trim();
  static const char *const SUFFIXES[] = {"INC", "INCORPORATED", "CORPORATION", "CORP", "SE", "SA",
                                         "PLC", "NV", "AG", "GROUP", "HOLDINGS", "HOLDING", "LTD",
                                         "CO", "COMPANY", "R", "CLASS A", "COMMON STOCK"};
  bool change = true;
  while (change) {
    change = false;
    for (const char *suffixe : SUFFIXES) {
      String fin = String(" ") + suffixe;
      if (s.endsWith(fin)) { s.remove(s.length() - fin.length()); s.trim(); change = true; }
    }
  }
  if (s.isEmpty()) s = code;
  strlcpy(sortie, s.c_str(), taille);
}

struct Cotation {
  bool ok;
  float prix, veille;
  char devise[8];
  char nom[64];
  float courbe[64];
  int nbCourbe;
};

static float pointsBruts[160];  // réservé à la tâche réseau (une seule à la fois)

// Cours actuel, veille, nom, et courbe de la journée (un point toutes les
// 15 minutes : ~35 pour une action, ~96 pour une devise ; trous ignorés ;
// ramenés à 64 points au plus, soit un par colonne de l'écran).
// v1.8 : période au choix (jour, 5 jours, mois, 6 mois, an) ; la « veille »
// devient alors la clôture d'avant la période, et la variation celle de la période.
Cotation lireCotation(const char *code, const PeriodeBourse &p, SessionHttps *session) {
  Cotation c = {};
  (void)session;  // v1.17 : chaque cours a sa connexion, lue au fil de l'eau (requeteJson)
  JsonDocument filtre;
  filtre["chart"]["result"][0]["meta"] = true;
  filtre["chart"]["result"][0]["indicators"]["quote"][0]["close"] = true;
  JsonDocument doc;
  if (!requeteJson(String("https://query1.finance.yahoo.com/v8/finance/chart/") + encoderUrl(code) +
                   "?range=" + p.plage + "&interval=" + p.intervalle, doc, filtre)) return c;
  JsonObject resultat = doc["chart"]["result"][0];
  JsonObject meta = resultat["meta"];
  c.prix = meta["regularMarketPrice"] | 0.0f;
  c.veille = meta["chartPreviousClose"] | (meta["previousClose"] | 0.0f);
  strlcpy(c.devise, meta["currency"] | "", sizeof c.devise);
  const char *nom = meta["longName"] | (meta["shortName"] | code);
  strlcpy(c.nom, nom, sizeof c.nom);
  c.ok = c.prix > 0;

  int n = 0;
  for (JsonVariant v : resultat["indicators"]["quote"][0]["close"].as<JsonArray>()) {
    if (!v.isNull() && n < 160) pointsBruts[n++] = v.as<float>();
  }
  // Filtre médian sur 3 points : efface les cotations aberrantes isolées
  // (fréquentes sur les devises le week-end) sans toucher aux tendances.
  if (n >= 5) {
    float precedent = pointsBruts[0];
    for (int i = 1; i < n - 1; i++) {
      float a = precedent, b = pointsBruts[i], c = pointsBruts[i + 1];
      precedent = b;
      pointsBruts[i] = fmaxf(fminf(a, b), fminf(fmaxf(a, b), c));
    }
  }
  if (n <= 64) {
    for (int i = 0; i < n; i++) c.courbe[i] = pointsBruts[i];
    c.nbCourbe = n;
  } else {  // moyenne par tranche pour ramener à 64 points
    for (int i = 0; i < 64; i++) {
      int debut = i * n / 64, fin = (i + 1) * n / 64;
      float somme = 0;
      for (int k = debut; k < fin; k++) somme += pointsBruts[k];
      c.courbe[i] = somme / (fin - debut);
    }
    c.nbCourbe = 64;
  }
  return c;
}

// Taux de conversion vers la devise d'affichage (v1.11 : plus seulement
// l'euro), mémorisés le temps d'une mise à jour.
struct Taux { char devise[4]; float valeur; };
Taux tauxConnus[6];
int nbTaux = 0;

float tauxVers(const char *devise, const char *cible, SessionHttps *session) {
  for (int i = 0; i < nbTaux; i++) if (strcmp(tauxConnus[i].devise, devise) == 0) return tauxConnus[i].valeur;
  char code[12];
  snprintf(code, sizeof code, "%s%s=X", devise, cible);  // ex. EURUSD=X
  Cotation c = lireCotation(code, PERIODES_BOURSE[0], session);  // taux du jour, quelle que soit la période
  float t = c.ok ? c.prix : 0;
  if (nbTaux < 6) { strlcpy(tauxConnus[nbTaux].devise, devise, 4); tauxConnus[nbTaux].valeur = t; nbTaux++; }
  return t;
}

// Renvoie le nombre de cours qui n'ont pas pu être lus (v1.10 : la tâche
// réseau réessaie alors au bout de 20 s, sans attendre le cycle complet).
int majBourse() {
  int echecs = 0;
  char codes[MAX_ACTIONS][16];
  xSemaphoreTake(verrou, portMAX_DELAY);
  int nb = reglages.nbActions;
  memcpy(codes, reglages.actions, sizeof codes);
  int periode = reglages.boursePeriode;
  const Devise &cible = DEVISES[reglages.devise];  // v1.11 : devise d'affichage
  uint32_t version = versionReglages;
  xSemaphoreGive(verrou);

  nbTaux = 0;
  // Une connexion par cours, refermée aussitôt (comme avant la 1.9) : l'essai
  // d'une connexion unique gardée ouverte (keep-alive) a donné de MOINS bons
  // résultats sur l'appareil (HTTP -7, 1 à 5 cours sur 10) ; la place gagnée
  // dans images.h suffit. SessionHttps(true) reste disponible.
  SessionHttps *session = nullptr;
  for (int i = 0; i < nb; i++) {
    if (version != versionReglages) return 0;  // réglages modifiés : on recommence
    const char *code = codes[i];
    Cotation c = lireCotation(code, PERIODES_BOURSE[periode], session);
    if (!c.ok) {  // on garde la dernière valeur connue, on note la tentative
      echecs++;
      xSemaphoreTake(verrou, portMAX_DELAY);
      if (version == versionReglages) actifs[i].tente = true;
      xSemaphoreGive(verrou);
      continue;
    }

    Actif a;
    a.ok = true;
    a.tente = true;
    nomAffichage(code, c.nom, a.nom, sizeof a.nom);
    a.variation = c.veille > 0 ? (c.prix - c.veille) / c.veille * 100.0f : 0;
    a.veille = c.veille;
    a.nbCourbe = c.nbCourbe;
    for (int k = 0; k < c.nbCourbe; k++) a.courbe[k] = c.courbe[k];

    float prix = c.prix;
    String devise = c.devise;
    if (devise == "GBp") { prix /= 100; devise = "GBP"; }  // Londres cote en pence
    strlcpy(a.deviseOrigine, devise.c_str(), sizeof a.deviseOrigine);
    a.paireDevises = String(code).endsWith("=X");
    bool sansUnite = strncmp(code, "^", 1) == 0 || a.paireDevises;

    if (sansUnite) {
      a.prix = prix;
    } else if (devise == cible.code) {
      a.prix = prix;
      strlcpy(a.unite, cible.symbole, sizeof a.unite);
    } else {
      float t = tauxVers(devise.c_str(), cible.code, session);
      if (t > 0) {
        a.prix = prix * t;
        a.converti = true;
        strlcpy(a.unite, cible.symbole, sizeof a.unite);
      } else {  // taux introuvable : cours dans sa devise d'origine (nouvel essai dans 20 s)
        echecs++;
        a.prix = prix;
        strlcpy(a.unite, devise == "USD" ? "$" : devise == "EUR" ? "€" : "", sizeof a.unite);
      }
    }

    xSemaphoreTake(verrou, portMAX_DELAY);
    if (version == versionReglages) actifs[i] = a;
    xSemaphoreGive(verrou);
  }
  bourseMajMillis = millis();
  return echecs;
}

// --- Tâche de fond --------------------------------------------------------

// v1.18 : une mise à jour (météo ou cours) attend qu'aucune image ne soit
// ouverte (90 s au plus : écrans Images et Bourse II à la suite ≈ 64 s), puis
// le signale à la séquence des écrans, qui n'ouvre pas de nouvelle image
// pendant ce temps (voir commun.h).
// v1.23 : la demande (connexionDemandee) fait figer un GIF de fond par la
// séquence, qui rend alors le décodeur en un tour de boucle (sequence.h).
// v1.23 (19/12) : « décodeur libre → connexions en cours » d'un seul tenant,
// sous verrouRelais (images.h, ouvrirImage fait l'inverse sous le même verrou).
void commencerConnexions() {
  demandeMillis = millis();
  connexionDemandee = true;
  for (uint32_t debut = millis();;) {
    bool libre;
    portENTER_CRITICAL(&verrouRelais);
    libre = !decodeurOccupe || millis() - debut >= 90000;
    if (libre) connexionsEnCours = true;
    portEXIT_CRITICAL(&verrouRelais);
    if (libre) break;
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  connexionDemandee = false;
}
void finirConnexions() {
  finConnexionsMillis = millis();
  connexionsEnCours = false;
}

void tacheReseau(void *) {
  installerEnregistreurPlantage();  // v1.22 : table du cœur 0 (plantage.h)
  uint32_t derniereMeteo = 0, derniereBourse = 0, versionVue = 0;
  bool premiereMeteo = true, premiereBourse = true;
  // v1.10 : cours ratés à la dernière mise à jour → UN nouvel essai 20 s plus
  // tard (pas davantage : un code mal saisi échouerait à chaque fois).
  int echecsBourse = 0;
  bool essaiRapideFait = false;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      uint32_t maintenant = millis();
      bool meteoOk;
      int intervalleMeteo, intervalleBourse;
      xSemaphoreTake(verrou, portMAX_DELAY);
      meteoOk = meteo.ok;
      intervalleMeteo = reglages.majMeteoMin;
      intervalleBourse = reglages.majBourseS;  // v1.9 : en secondes
      if (versionReglages != versionVue) {  // réglages modifiés : tout recharger
        versionVue = versionReglages;
        premiereMeteo = premiereBourse = true;
      }
      xSemaphoreGive(verrou);
      // Réessaie toutes les minutes tant que la météo n'a pas été obtenue.
      if (premiereMeteo || maintenant - derniereMeteo >= (meteoOk ? intervalleMeteo * 60000UL : 60000UL)) {
        commencerConnexions();
        majMeteo();
        finirConnexions();
        derniereMeteo = maintenant;
        premiereMeteo = false;
      }
      uint32_t delaiBourse = intervalleBourse * 1000UL;
      bool rapide = echecsBourse > 0 && !essaiRapideFait && delaiBourse > 20000UL;
      if (rapide) delaiBourse = 20000UL;  // cours ratés : nouvel essai dans 20 s
      if (premiereBourse || maintenant - derniereBourse >= delaiBourse) {
        commencerConnexions();
        echecsBourse = majBourse();
        finirConnexions();
        essaiRapideFait = rapide && !premiereBourse;
        derniereBourse = maintenant;
        premiereBourse = false;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}
