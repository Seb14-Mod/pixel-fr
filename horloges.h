// Horloges animées (v1.5), écrites pour pixel-fr :
//  - « blocs » : les chiffres se construisent avec de petits blocs de couleur
//    qui tombent du haut de l'écran ; quand un chiffre change, ses blocs
//    s'effondrent vers le bas et les nouveaux tombent à leur place ;
//  - « morphing » : heures, minutes et secondes en chiffres à 7 segments ; à
//    chaque changement, les segments rétrécissent et grandissent en douceur.
// Redessinées toutes les 25 ms par sequence.h.
#pragma once

// Même ordre que NOMS_STYLES_HORLOGE (reglages.h).
enum StyleHorloge { STYLE_CLASSIQUE, STYLE_BLOCS, STYLE_MORPHING, STYLE_METEO, STYLE_ALTERNER };
static const int NB_STYLES_ALTERNES = 4;  // « alterner » passe par les 4 styles
static const uint32_t PERIODE_HORLOGE_ANIMEE_MS = 25;

float lisser(float p) {  // départ et arrivée en douceur
  if (p <= 0) return 0;
  if (p >= 1) return 1;
  return p * p * (3 - 2 * p);
}

void dateDuJour(const struct tm &t, char *sortie, size_t taille) {
  snprintf(sortie, taille, "%s %d %s", jourCourt(t.tm_wday), t.tm_mday, moisCourt(t.tm_mon));
}

// ═══ Morphing ═══════════════════════════════════════════════════════════════
// Chiffre de 7x14 pixels, trait de 2. Segments a (haut), b, c (droite),
// d (bas), e, f (gauche), g (milieu) ; bit 6 = a … bit 0 = g.

static const uint8_t SEGMENTS[10] = {0b1111110, 0b0110000, 0b1101101, 0b1111001, 0b0110011,
                                     0b1011011, 0b1011111, 0b1110000, 0b1111111, 0b1111011};
static const int8_t GEOMETRIE_SEGMENTS[7][4] = {  // x, y, largeur, hauteur
  {0, 0, 7, 2}, {5, 0, 2, 8}, {5, 6, 2, 8}, {0, 12, 7, 2}, {0, 6, 2, 8}, {0, 0, 2, 8}, {0, 6, 7, 2}};
static const uint32_t DUREE_MORPH_MS = 400;
static const int X_MORPH[6] = {2, 11, 24, 33, 46, 55};  // HH:MM:SS sur 60 px
static const int Y_MORPH = 2;

struct ChiffreMorph { int8_t de, vers; uint32_t debut; };
ChiffreMorph morph[6];

void commencerMorphing() {
  for (ChiffreMorph &c : morph) c = {-1, -1, 0};  // les chiffres apparaîtront en grandissant
}

// Segment réduit à la proportion q (0 à 1) de sa longueur, autour de son milieu.
void dessinerSegment(int x, int y, int s, float q, uint16_t couleur) {
  const int8_t *g = GEOMETRIE_SEGMENTS[s];
  int w = g[2], h = g[3];
  if (w > h) {
    int l = (int)(w * q + 0.5f);
    if (l > 0) toile->fillRect(x + g[0] + (w - l) / 2, y + g[1], l, h, couleur);
  } else {
    int l = (int)(h * q + 0.5f);
    if (l > 0) toile->fillRect(x + g[0], y + g[1] + (h - l) / 2, w, l, couleur);
  }
}

void dessinerChiffreMorph(int x, int y, ChiffreMorph &c, int chiffre, uint32_t maintenant, uint16_t couleur) {
  if (chiffre != c.vers) {
    c.de = c.vers;
    c.vers = chiffre;
    c.debut = maintenant;
  }
  // Première moitié : les segments en trop rétrécissent ; seconde moitié : les
  // nouveaux grandissent (sans passer par un « 8 » illisible).
  float brut = (maintenant - c.debut) / (float)DUREE_MORPH_MS;
  float sortie = 1.0f - lisser(brut * 2), entree = lisser(brut * 2 - 1);
  uint8_t avant = c.de >= 0 ? SEGMENTS[c.de] : 0, apres = c.vers >= 0 ? SEGMENTS[c.vers] : 0;  // -1 = case vide
  for (int s = 0; s < 7; s++) {
    bool a = avant & (0x40 >> s), b = apres & (0x40 >> s);
    float q = a && b ? 1.0f : b ? entree : a ? sortie : 0.0f;
    if (q > 0) dessinerSegment(x, y, s, q, couleur);
  }
}

void dessinerHorlogeMorphing() {
  struct tm t;
  if (!heureLocale(t)) { dessinerHorloge(); return; }
  toile->fillScreen(NOIR);
  uint32_t m = millis();
  int h = heureAffichee(t.tm_hour);
  int ch[6] = {reglages.format12h && h < 10 ? -1 : h / 10, h % 10, t.tm_min / 10, t.tm_min % 10, t.tm_sec / 10, t.tm_sec % 10};
  uint16_t couleurs[3] = {couleur565(reglages.couleurChiffres), couleur565(reglages.couleurMinutes),
                          couleur565(reglages.couleurSecondes)};
  for (int i = 0; i < 6; i++) dessinerChiffreMorph(X_MORPH[i], Y_MORPH, morph[i], ch[i], m, couleurs[i / 2]);
  uint16_t deuxPoints = couleur565(reglages.couleurDeuxPoints);
  if (m - morph[5].debut < 500) {  // deux-points : allumés la première demi-seconde
    for (int x : {20, 42}) {
      toile->fillRect(x, Y_MORPH + 3, 2, 2, deuxPoints);
      toile->fillRect(x, Y_MORPH + 9, 2, 2, deuxPoints);
    }
  }
  char date[20];
  uint16_t couleurDate = couleur565(reglages.couleurDate);
  if (reglages.format12h) {  // « Dim 22 » + petit A ou P
    snprintf(date, sizeof date, "%s %d", jourCourt(t.tm_wday), t.tm_mday);
    int x = (LARGEUR - largeurTexte(date) - 5) / 2;
    x = dessinerTexte(x, 22, date, couleurDate);
    dessinerMini(x + 1, 23, t.tm_hour < 12 ? "A" : "P", deuxPoints);
  } else {
    dateDuJour(t, date, sizeof date);
    texteCentre(22, date, couleurDate);
  }
  afficherToile();
}

// ═══ Horloge météo (v1.7) ═══════════════════════════════════════════════════
// L'heure en grand, dessous l'icône météo animée, la température et la date —
// comme le thème « horloge météo » du firmware d'origine.

Meteo meteoHorloge;              // copie rafraîchie toutes les 2 s (évite le verrou à chaque image)
uint32_t copieMeteoHorloge = 0;
bool meteoHorlogeOk = false;

void dessinerHorlogeMeteo() {
  struct tm t;
  if (!heureLocale(t)) { dessinerHorloge(); return; }
  uint32_t m = millis();
  if (!copieMeteoHorloge || m - copieMeteoHorloge > 2000) {
    meteoHorlogeOk = copierMeteo(meteoHorloge);
    copieMeteoHorloge = m | 1;
  }
  toile->fillScreen(NOIR);
  dessinerHeureGrand(1, t);

  uint16_t couleurDate = couleur565(reglages.couleurDate);
  char date[20];
  if (meteoHorlogeOk) {
    dessinerIconeAnimee(decrireMeteo(meteoHorloge.code).icone, 1, 18, m / 250);
    char temp[8];
    snprintf(temp, sizeof temp, "%d°", (int)roundf(meteoHorloge.temperature));
    int x = dessinerTexte(15, 21, temp, BLANC) + 2;
    snprintf(date, sizeof date, "%s %d", jourCourt(t.tm_wday), t.tm_mday);
    if (x + largeurTexte(date) > LARGEUR) snprintf(date, sizeof date, "%d", t.tm_mday);
    dessinerTexte(LARGEUR - largeurTexte(date), 21, date, couleurDate);
  } else {  // météo pas encore reçue : la date seule
    dateDuJour(t, date, sizeof date);
    texteCentre(21, date, couleurDate);
  }
  toile->drawFastHLine(0, 31, (t.tm_sec + 1) * LARGEUR / 60, couleur565(reglages.couleurSecondes));
  afficherToile();
}

// ═══ Blocs qui tombent ══════════════════════════════════════════════════════
// Chiffres de 5x7 cellules ; une cellule = bloc de 2x2 pixels (chiffre 10x14).

static const uint8_t CHIFFRES_BLOCS[10][7] = {
  {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},
  {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},
  {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},
  {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110},
  {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},
  {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110},
  {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110},
  {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000},
  {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110},
  {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100}};
static const int X_BLOCS[4] = {6, 18, 36, 48};  // HH:MM sur 52 px, centré
// v1.19 : avec les secondes, HH:MM serré à gauche (deux-points en 24-25) et
// les secondes en petit à droite (52-62), alignées en bas des chiffres.
static const int X_BLOCS_SECONDES[4] = {0, 12, 28, 40};
static const int Y_BLOCS = 2;
inline int xBloc(int position) { return (reglages.afficherSecondes ? X_BLOCS_SECONDES : X_BLOCS)[position]; }
// Durées à la vitesse « normale » ; multipliées selon le réglage (v1.6).
static const uint32_t CHUTE_MS = 380;           // chute d'un bloc jusqu'à sa place
static const uint32_t INTERVALLE_BLOCS_MS = 28; // un nouveau bloc tous les 28 ms
static const uint32_t EFFONDREMENT_MS = 650;    // l'ancien chiffre tombe hors de l'écran
static const float FACTEURS_VITESSE_BLOCS[] = {1.7f, 1.0f, 0.6f};  // lente, normale, rapide
static const uint16_t PALETTE_BLOCS[] = {ROUGE, ORANGE, JAUNE, VERT, CYAN, BLEU, rgb(190, 70, 255)};

struct ChiffreBlocs { int8_t ancien, actuel; uint32_t debut; };
ChiffreBlocs blocs[6];  // HH MM, puis (v1.20) les secondes en petits blocs

void commencerBlocs() {
  for (ChiffreBlocs &b : blocs) b = {-1, -1, 0};  // les chiffres se construiront à l'arrivée
}

uint16_t couleurBloc(int position, int chiffre, int k) {
  if (!reglages.blocsMulticolores)
    return couleur565(position >= 4 ? reglages.couleurSecondes : position < 2 ? reglages.couleurChiffres : reglages.couleurMinutes);
  return PALETTE_BLOCS[(k * 3 + chiffre * 5 + position * 2) % 7];
}

// Parcourt les cellules d'un chiffre de bas en haut (sens alterné à chaque
// ligne) : c'est l'ordre d'arrivée des blocs.
template <typename F> void pourChaqueBloc(int chiffre, F action) {
  if (chiffre < 0) return;  // case vide (12 heures : « 9:05 »)
  int k = 0;
  for (int r = 6; r >= 0; r--)
    for (int i = 0; i < 5; i++) {
      int c = (r % 2) ? i : 4 - i;
      if (CHIFFRES_BLOCS[chiffre][r] & (0x10 >> c)) action(k++, r, c);
    }
}

// x0, y0 : coin du chiffre ; cel : côté d'un bloc (2 px pour HH:MM, 1 px pour
// les secondes, v1.20) ; f : facteur de durée ; retard : décalage du départ
// (cascade de gauche à droite) à l'arrivée et à un changement de chiffre.
void dessinerChiffreBlocs(int position, ChiffreBlocs &b, int chiffre, uint32_t maintenant,
                          int x0, int y0, int cel, float f, uint32_t retardArrivee, uint32_t retardChangement) {
  if (chiffre != b.actuel) {
    bool arrivee = b.actuel < 0;
    b.ancien = b.actuel;
    b.actuel = chiffre;
    b.debut = maintenant + (arrivee ? retardArrivee : retardChangement);
  }
  long ecoule = (long)(maintenant - b.debut);
  long effondrement = (long)(EFFONDREMENT_MS * f), chute = (long)(CHUTE_MS * f);

  // 1. L'ancien chiffre s'effondre : chaque bloc tombe avec un petit retard.
  if (b.ancien >= 0 && ecoule < effondrement) {
    pourChaqueBloc(b.ancien, [&](int k, int r, int c) {
      long t = ecoule - (long)(((k * 37) % 9) * 22 * f);
      float d = t > 0 ? t / (420.0f * f) : 0;
      int y = y0 + r * cel + (int)(36 * d * d);
      if (y < HAUTEUR) toile->fillRect(x0 + c * cel, y, cel, cel, couleurBloc(position, b.ancien, k));
    });
  }

  // 2. Le nouveau chiffre se construit, bloc par bloc, en tombant d'en haut.
  long debutConstruction = b.ancien >= 0 ? effondrement : 0;
  pourChaqueBloc(b.actuel, [&](int k, int r, int c) {
    long t = ecoule - debutConstruction - (long)(k * INTERVALLE_BLOCS_MS * f);
    if (t < 0) return;
    int yFinal = y0 + r * cel;
    float p = t >= chute ? 1.0f : t / (float)chute;
    int y = -cel + (int)((yFinal + cel) * p * p);  // accélère comme une chute
    toile->fillRect(x0 + c * cel, y, cel, cel, couleurBloc(position, b.actuel, k));
  });
}

void dessinerHorlogeBlocs() {
  struct tm t;
  if (!heureLocale(t)) { dessinerHorloge(); return; }
  toile->fillScreen(NOIR);
  uint32_t m = millis();
  int h = heureAffichee(t.tm_hour);
  int ch[4] = {reglages.format12h && h < 10 ? -1 : h / 10, h % 10, t.tm_min / 10, t.tm_min % 10};
  float f = FACTEURS_VITESSE_BLOCS[reglages.vitesseBlocs];
  for (int i = 0; i < 4; i++)
    dessinerChiffreBlocs(i, blocs[i], ch[i], m, xBloc(i), Y_BLOCS, 2, f, (uint32_t)(i * 250 * f), (uint32_t)(i * 120 * f));
  uint16_t couleurDate = couleur565(reglages.couleurDate), deuxPoints = couleur565(reglages.couleurDeuxPoints);
  int xDeuxPoints = reglages.afficherSecondes ? 24 : 31;  // v1.19
  if (t.tm_sec % 2 == 0) {  // deux-points clignotants
    toile->fillRect(xDeuxPoints, Y_BLOCS + 3, 2, 2, deuxPoints);
    toile->fillRect(xDeuxPoints, Y_BLOCS + 9, 2, 2, deuxPoints);
  }
  if (reglages.afficherSecondes) {
    // v1.19 : secondes en petit, en bas à droite ; v1.20 : en blocs de 1 pixel
    // qui tombent aussi (5x7, x 52 et 58). Animation ~3 fois plus rapide que
    // pour HH:MM, pour finir avant la seconde suivante (~0,5 s à vitesse normale).
    int s[2] = {t.tm_sec / 10, t.tm_sec % 10};
    for (int i = 0; i < 2; i++)
      dessinerChiffreBlocs(4 + i, blocs[4 + i], s[i], m, 52 + i * 6, Y_BLOCS + 7, 1, 0.3f * f, i * 40, i * 40);
    if (reglages.format12h) dessinerMini(56, Y_BLOCS, t.tm_hour < 12 ? "A" : "P", deuxPoints);
  } else if (reglages.format12h) {
    dessinerMini(60, Y_BLOCS, t.tm_hour < 12 ? "A" : "P", deuxPoints);
  }
  char date[20];
  dateDuJour(t, date, sizeof date);
  texteCentre(21, date, couleurDate);
  toile->drawFastHLine(0, 31, (t.tm_sec + 1) * LARGEUR / 60, couleur565(reglages.couleurSecondes));  // comme l'horloge classique
  afficherToile();
}
