// Écran Éphéméride (v1.7), deux pages :
//  0. le jour : « Dimanche / 22 novembre / Bonne fête / Cécile » (fetes.h) ;
//  1. soleil et lune : lever, coucher et durée du jour (données Open-Meteo),
//     phase de la lune (calculée sur l'appareil, sans Internet).
// Plus l'alerte pluie et les notifications, qui interrompent la séquence.
#pragma once
#include "fetes.h"

static const char *const JOURS_LONGS[] = {"Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"};
static const char *const MOIS_LONGS[] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet",
                                         "août", "septembre", "octobre", "novembre", "décembre"};
// v1.10 : en anglais
static const char *const JOURS_LONGS_EN[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *const MOIS_LONGS_EN[] = {"January", "February", "March", "April", "May", "June", "July",
                                            "August", "September", "October", "November", "December"};

// Texte centré dans la zone [x0, 64[, ou défilant en boucle s'il est trop long.
void texteDansZone(int x0, int y, const char *t, uint16_t couleur, uint32_t ms) {
  int l = largeurTexte(t), zone = LARGEUR - x0;
  if (l <= zone) { dessinerTexte(x0 + (zone - l) / 2, y, t, couleur); return; }
  int boucle = l + 20, d = (ms / 40) % boucle;
  dessinerTexte(x0 - d, y, t, couleur);
  dessinerTexte(x0 - d + boucle, y, t, couleur);
  if (x0 > 0) toile->fillRect(0, y, x0, 8, NOIR);  // efface ce qui dépasse à gauche
}

// --- Lune -----------------------------------------------------------------
// Âge depuis la nouvelle lune du 6 janvier 2000 (lunaison moyenne) : précis
// à quelques heures près, largement assez pour l'affichage.
struct Lune { float fraction; float eclairee; int phase; };  // fraction 0 à 1, phase 0 à 7

Lune calculerLune(time_t t) {
  const double LUNAISON = 29.530588853;
  double jd = t / 86400.0 + 2440587.5;
  double age = fmod(jd - 2451550.1, LUNAISON);
  if (age < 0) age += LUNAISON;
  Lune l;
  l.fraction = age / LUNAISON;
  l.eclairee = (1 - cos(2 * M_PI * l.fraction)) / 2;
  // Nouvelle lune, quartiers et pleine lune : à un jour près du moment exact
  // (comme dans les calendriers) ; entre les deux, croissant ou gibbeuse.
  const double QUART = LUNAISON / 4;
  int principal = (int)floor(age / QUART + 0.5);  // 0 à 4 (4 = nouvelle lune suivante)
  if (fabs(age - principal * QUART) <= 1.0) l.phase = (principal % 4) * 2;
  else l.phase = (int)floor(age / QUART) * 2 + 1;
  return l;
}

static const char *const PHASES_LUNE[8] = {"Nouvelle lune", "Premier croissant", "Premier quartier",
                                           "Gibbeuse croissante", "Pleine lune", "Gibbeuse décroissante",
                                           "Dernier quartier", "Dernier croissant"};
static const char *const PHASES_LUNE_EN[8] = {"New moon", "Waxing crescent", "First quarter", "Waxing gibbous",
                                              "Full moon", "Waning gibbous", "Last quarter", "Waning crescent"};

// Disque de rayon r : partie éclairée à droite quand la lune croît, à gauche
// quand elle décroît (vue de l'hémisphère nord).
void dessinerLune(int cx, int cy, int r, const Lune &l) {
  float k = cosf(2 * M_PI * l.fraction);
  for (int y = -r; y <= r; y++) {
    float w = sqrtf((float)(r * r - y * y));
    for (int x = -r; x <= r; x++) {
      if (x * x + y * y > r * r + r / 2) continue;
      bool eclaire = l.eclairee > 0.97f || (l.eclairee >= 0.03f && (l.fraction < 0.5f ? x > k * w : x < -k * w));
      toile->drawPixel(cx + x, cy + y, eclaire ? rgb(255, 235, 160) : rgb(35, 35, 48));
    }
  }
}

// --- Soleil ---------------------------------------------------------------

// Flèche au-dessus d'un demi-soleil posé sur l'horizon (7x7).
static const uint8_t SOLEIL_LEVANT[7] = {0b0001000, 0b0011100, 0b0000000, 0b0011100, 0b0111110, 0b0111110, 0b1111111};
static const uint8_t SOLEIL_COUCHANT[7] = {0b0011100, 0b0001000, 0b0000000, 0b0011100, 0b0111110, 0b0111110, 0b1111111};

void dessinerPetitMotif(const uint8_t *m, int x, int y, uint16_t couleur) {
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 7; c++)
      if (m[r] & (0x40 >> c)) toile->drawPixel(x + c, y + r, couleur);
}

int minutesDe(const char *hhmm) {  // « 08:12 » → 492, -1 si absent
  if (strlen(hhmm) < 5) return -1;
  return atoi(hhmm) * 60 + atoi(hhmm + 3);
}

// --- Pages ----------------------------------------------------------------

void dessinerEphemeride(int page, uint32_t ms) {
  struct tm t;
  if (!heureLocale(t)) { dessinerAttente(T("Éphéméride", "Almanac"), T("heure...", "time...")); return; }
  toile->fillScreen(NOIR);

  if (page == 0 && langue) {
    // v1.10, en anglais : les fêtes du calendrier (fetes.h) sont françaises ;
    // à la place, la semaine et le jour de l'année. « November 23 » / « Nov 23 ».
    texteCentre(0, JOURS_LONGS_EN[t.tm_wday], JAUNE);
    char date[24], ligne[24];
    snprintf(date, sizeof date, "%s %d", MOIS_LONGS_EN[t.tm_mon], t.tm_mday);
    if (largeurTexte(date) > LARGEUR) snprintf(date, sizeof date, "%s %d", MOIS_EN[t.tm_mon], t.tm_mday);
    texteCentre(8, date, BLANC);
    strftime(ligne, sizeof ligne, "Week %V", &t);
    texteCentre(16, ligne, GRIS);
    snprintf(ligne, sizeof ligne, "Day %d", t.tm_yday + 1);  // « Day 327/365 » : 65 px, trop large
    texteCentre(24, ligne, CYAN);

  } else if (page == 0) {
    texteCentre(0, JOURS_LONGS[t.tm_wday], JAUNE);
    char date[24];
    snprintf(date, sizeof date, "%d %s", t.tm_mday, MOIS_LONGS[t.tm_mon]);
    if (largeurTexte(date) > LARGEUR) snprintf(date, sizeof date, "%d %s.", t.tm_mday, MOIS[t.tm_mon]);
    texteCentre(8, date, BLANC);
    const char *fete = feteDuJour(t.tm_mon + 1, t.tm_mday);
    if (fete[0] == '*') {  // jour férié ou fête : sans « Bonne fête »
      texteDansZone(0, 20, fete + 1, ORANGE, ms);
    } else if (fete[0]) {
      texteCentre(16, "Bonne fête", GRIS);
      texteDansZone(0, 24, fete, CYAN, ms);
    }

  } else {
    // Soleil : lever, coucher (colonne de gauche), durée du jour (à droite).
    Meteo m;
    bool ok = copierMeteo(m);
    char lever[8] = "--", coucher[8] = "--", duree[8] = "--";
    if (ok) {
      heureCourte(m.lever, lever, sizeof lever);
      heureCourte(m.coucher, coucher, sizeof coucher);
      int l = minutesDe(m.lever), c = minutesDe(m.coucher);
      if (l >= 0 && c > l) snprintf(duree, sizeof duree, "%dh%02d", (c - l) / 60, (c - l) % 60);
    }
    dessinerPetitMotif(SOLEIL_LEVANT, 0, 1, JAUNE);
    dessinerTexte(9, 1, lever, JAUNE);
    dessinerPetitMotif(SOLEIL_COUCHANT, 0, 9, ORANGE);
    dessinerTexte(9, 9, coucher, ORANGE);
    dessinerTexte(41, 1, T("Jour", "Day"), GRIS);
    dessinerTexte(41, 9, duree, BLANC);

    // Lune : phase (défile si trop longue), pourcentage éclairé, dessin.
    Lune lune = calculerLune(time(nullptr));
    texteDansZone(17, 17, langue ? PHASES_LUNE_EN[lune.phase] : PHASES_LUNE[lune.phase], rgb(255, 235, 160), ms);
    char pct[8];
    snprintf(pct, sizeof pct, "%d %%", (int)roundf(lune.eclairee * 100));
    texteDansZone(17, 25, pct, GRIS, ms);
    dessinerLune(7, 24, 6, lune);
  }
  afficherToile();
}

// ═══ Alerte pluie ═══════════════════════════════════════════════════════════
// « Pluie dans 20 min » quand il ne pleut pas encore et que la pluie arrive
// dans l'heure (prévision par quart d'heure d'Open-Meteo).

static const float SEUIL_PLUIE_MM = 0.1f;  // par quart d'heure (0,4 mm/h)

bool pluieAttendue(const Meteo &m, int &minutes, float &intensite) {
  if (!m.ok || m.nbPluie < 2 || !m.pluieDebut) return false;
  if (millis() - m.majMillis > 45UL * 60000) return false;  // prévision trop ancienne
  time_t maintenant = time(nullptr);
  if (maintenant < 1700000000) return false;
  long ecart = (long)(maintenant - m.pluieDebut);
  int courant = ecart < 0 ? 0 : ecart / 900;
  if (courant >= m.nbPluie) return false;
  if (m.pluie15[courant] >= SEUIL_PLUIE_MM) return false;  // il pleut déjà
  for (int i = courant + 1; i < m.nbPluie; i++) {
    long dans = (long)(m.pluieDebut + i * 900L - maintenant);
    if (dans > 3600) break;
    if (m.pluie15[i] >= SEUIL_PLUIE_MM) {
      minutes = dans / 60;
      intensite = m.pluie15[i];
      if (i + 1 < m.nbPluie && m.pluie15[i + 1] > intensite) intensite = m.pluie15[i + 1];
      return true;
    }
  }
  return false;
}

void dessinerAlertePluie(int minutes, float intensite, uint32_t ms) {
  toile->fillScreen(NOIR);
  texteCentre(0, T("Pluie dans", "Rain in"), CYAN);
  dessinerIconeAnimee(I_PLUIE, 2, 10, ms / 250);
  int arrondi = ((minutes + 2) / 5) * 5;
  if (arrondi < 5) arrondi = 5;
  char n[6];
  snprintf(n, sizeof n, "%d", arrondi);
  int x = dessinerTexte(18, 9, n, BLANC, 2);
  dessinerTexte(x + 2, 16, "min", BLANC);
  const char *mot = intensite < 0.5f ? T("faible", "light") : intensite < 1.5f ? T("modérée", "moderate") : T("forte", "heavy");
  texteCentre(25, mot, intensite < 1.5f ? GRIS : ORANGE);
  afficherToile();
}

// ═══ Notifications ══════════════════════════════════════════════════════════
// Envoyées par /notifier?texte=… : affichées tout de suite, en grand, dans un
// cadre clignotant ; jusqu'à 4 en attente.

struct Notification {
  char texte[MAX_CARACTERES_MESSAGE * 3 + 1];
  int couleur;   // indice dans NOMS_COULEURS
  int passages;  // nombre de passages du texte
};
static const int MAX_NOTIFICATIONS = 4;
Notification notifications[MAX_NOTIFICATIONS];
int nbNotifications = 0;

bool ajouterNotification(const char *texte, int couleur, int passages) {
  if (nbNotifications >= MAX_NOTIFICATIONS) return false;
  Notification &n = notifications[nbNotifications++];
  strlcpy(n.texte, texte, sizeof n.texte);
  n.couleur = couleur;
  n.passages = passages;
  return true;
}

void retirerNotification() {
  if (nbNotifications == 0) return;
  for (int i = 1; i < nbNotifications; i++) notifications[i - 1] = notifications[i];
  nbNotifications--;
}
