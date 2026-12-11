// Texte français sur l'écran : police 5x7 d'Adafruit GFX (page de code CP437,
// qui contient é è à ç û °…) avec conversion depuis l'UTF-8, plus un glyphe
// « € » dessiné à la main (absent du CP437). Vérifié sur l'appareil le 22/11.
#pragma once

static const uint32_t EURO = 0x20AC;

// Lit un caractère UTF-8 et avance le pointeur.
uint32_t lireUtf8(const char *&p) {
  const uint8_t *s = (const uint8_t *)p;
  uint32_t u;
  int n;
  if (s[0] < 0x80) {
    u = s[0]; n = 1;
  } else if ((s[0] & 0xE0) == 0xC0 && s[1]) {
    u = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F); n = 2;
  } else if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
    u = ((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F); n = 3;
  } else {
    u = '?'; n = 1;
    while ((s[n] & 0xC0) == 0x80) n++;
  }
  p += n;
  // v1.17 : sélecteur de variante (U+FE0F) des émojis tapés sur téléphone
  // (« ❤️ » = ❤ + FE0F) : sauté, il ne prend pas de place à l'écran.
  if ((uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xB8 && (uint8_t)p[2] == 0x8F) p += 3;
  return u;
}

int versCp437(uint32_t u) {
  if (u < 0x80) return (int)u;
  switch (u) {
    case 0xE9: return 0x82;  // é
    case 0xE8: return 0x8A;  // è
    case 0xEA: return 0x88;  // ê
    case 0xEB: return 0x89;  // ë
    case 0xE0: return 0x85;  // à
    case 0xE2: return 0x83;  // â
    case 0xE7: return 0x87;  // ç
    case 0xEE: return 0x8C;  // î
    case 0xEF: return 0x8B;  // ï
    case 0xF4: return 0x93;  // ô
    case 0xFB: return 0x96;  // û
    case 0xF9: return 0x97;  // ù
    case 0xFC: return 0x81;  // ü
    case 0xC9: return 0x90;  // É
    case 0xC7: return 0x80;  // Ç
    case 0xB0: return 0xF8;  // °
    case 0xB7: return 0xFA;  // ·
    case 0x2248: return 0xF7;  // ≈
    case 0x2191: return 0x18;  // ↑
    case 0x2193: return 0x19;  // ↓
    case 0x2192: return 0x1A;  // →
    case 0x25B2: return 0x1E;  // ▲
    case 0x25BC: return 0x1F;  // ▼
    // v1.4 (messages tapés au clavier ou sur téléphone) — liste tenue à jour
    // avec SPECIAUX dans page-reglages.h.
    case 0xE4: return 0x84;  // ä
    case 0xF6: return 0x94;  // ö
    case 0xC4: return 0x8E;  // Ä
    case 0xD6: return 0x99;  // Ö
    case 0xDC: return 0x9A;  // Ü
    case 0xF1: return 0xA4;  // ñ
    case 0xD1: return 0xA5;  // Ñ
    case 0xAB: return 0xAE;  // «
    case 0xBB: return 0xAF;  // »
    case 0xA3: return 0x9C;  // £
    case 0xA5: return 0x9D;  // ¥ (v1.11, devise yen)
    // v1.17 : symboles présents dans la police (CP437), pour les messages
    case 0x263A: return 0x01;  // ☺
    case 0x263B: return 0x02;  // ☻
    case 0x2665: case 0x2764: return 0x03;  // ♥ (et ❤ des claviers de téléphone)
    case 0x2666: return 0x04;  // ♦
    case 0x2663: return 0x05;  // ♣
    case 0x2660: return 0x06;  // ♠
    case 0x266A: return 0x0D;  // ♪
    case 0x266B: return 0x0E;  // ♫
    case 0x263C: return 0x0F;  // ☼
    case 0xA0: case 0x202F: return ' ';     // espaces insécables
    case 0x2018: case 0x2019: return '\'';  // apostrophes typographiques
    case 0x201C: case 0x201D: return '"';
    case 0x2013: case 0x2014: return '-';   // tirets
    // capitales accentuées absentes du CP437 : lettre sans accent
    case 0xC0: case 0xC2: return 'A';
    case 0xC8: case 0xCA: case 0xCB: return 'E';
    case 0xCE: case 0xCF: return 'I';
    case 0xD4: return 'O';
    case 0xD9: case 0xDB: return 'U';
    default: return '?';
  }
}

static const uint8_t GLYPHE_EURO[7] = {0b00111, 0b01000, 0b11110, 0b01000, 0b11110, 0b01000, 0b00111};

void dessinerCaractere(int x, int y, uint32_t u, uint16_t couleur, uint8_t taille) {
  if (u == EURO) {
    for (int r = 0; r < 7; r++)
      for (int c = 0; c < 5; c++)
        if (GLYPHE_EURO[r] & (1 << (4 - c))) toile->fillRect(x + c * taille, y + r * taille, taille, taille, couleur);
    return;
  }
  // fond = couleur du texte → fond transparent
  toile->drawChar(x, y, (unsigned char)versCp437(u), couleur, couleur, taille);
}

int nbCaracteres(const char *t) {
  int n = 0;
  while (*t) { lireUtf8(t); n++; }
  return n;
}

// Largeur en pixels (6 pixels par caractère à la taille 1, sans l'espace final).
int largeurTexte(const char *t, uint8_t taille = 1) {
  int n = nbCaracteres(t);
  return n ? n * 6 * taille - taille : 0;
}

// Dessine et renvoie la position x de fin.
int dessinerTexte(int x, int y, const char *t, uint16_t couleur, uint8_t taille = 1) {
  while (*t) {
    uint32_t u = lireUtf8(t);
    dessinerCaractere(x, y, u, couleur, taille);
    x += 6 * taille;
  }
  return x;
}

void texteCentre(int y, const char *t, uint16_t couleur, uint8_t taille = 1) {
  dessinerTexte((LARGEUR - largeurTexte(t, taille)) / 2, y, t, couleur, taille);
}

// Raccourcit un texte (caractère par caractère) pour tenir dans une largeur.
void tronquer(char *t, int largeurMax, uint8_t taille = 1) {
  while (largeurTexte(t, taille) > largeurMax) {
    int n = strlen(t);
    if (!n) return;
    int i = n - 1;
    while (i > 0 && ((uint8_t)t[i] & 0xC0) == 0x80) i--;
    t[i] = 0;
  }
}

// --- Mini police 3x5 : chiffres et « - / + % , . », pour caser « 22/14 »
// dans une colonne de 21 pixels (prévisions) ou « -6,6% » à côté d'un prix.
// Glyphes de 3 colonnes (avance 4 px), virgule et point d'une colonne (avance 2).
struct GlypheMini { char c; uint8_t largeur; uint8_t lignes[5]; };
static const GlypheMini MINI_POLICE[] = {
  {'0', 3, {0b111, 0b101, 0b101, 0b101, 0b111}}, {'1', 3, {0b010, 0b110, 0b010, 0b010, 0b111}},
  {'2', 3, {0b111, 0b001, 0b111, 0b100, 0b111}}, {'3', 3, {0b111, 0b001, 0b011, 0b001, 0b111}},
  {'4', 3, {0b101, 0b101, 0b111, 0b001, 0b001}}, {'5', 3, {0b111, 0b100, 0b111, 0b001, 0b111}},
  {'6', 3, {0b111, 0b100, 0b111, 0b101, 0b111}}, {'7', 3, {0b111, 0b001, 0b001, 0b010, 0b010}},
  {'8', 3, {0b111, 0b101, 0b111, 0b101, 0b111}}, {'9', 3, {0b111, 0b101, 0b111, 0b001, 0b111}},
  {'-', 3, {0b000, 0b000, 0b111, 0b000, 0b000}}, {'/', 3, {0b001, 0b001, 0b010, 0b100, 0b100}},
  {'+', 3, {0b000, 0b010, 0b111, 0b010, 0b000}}, {'%', 3, {0b101, 0b001, 0b010, 0b100, 0b101}},
  {',', 1, {0b0, 0b0, 0b0, 0b1, 0b1}},           {'.', 1, {0b0, 0b0, 0b0, 0b0, 0b1}},
  {':', 1, {0b0, 0b1, 0b0, 0b1, 0b0}},
  // v1.8 : période de la courbe (5J, 1M, 6M, 1A) et matin / après-midi (A, P)
  {'J', 3, {0b001, 0b001, 0b001, 0b101, 0b111}}, {'M', 3, {0b101, 0b111, 0b111, 0b101, 0b101}},
  {'A', 3, {0b010, 0b101, 0b111, 0b101, 0b101}}, {'P', 3, {0b110, 0b101, 0b110, 0b100, 0b100}}};

const GlypheMini *glypheMini(char c) {
  for (const GlypheMini &g : MINI_POLICE) if (g.c == c) return &g;
  return nullptr;
}

int largeurMini(const char *t) {
  int l = 0;
  for (; *t; t++) {
    const GlypheMini *g = glypheMini(*t);
    l += (g ? g->largeur : 3) + 1;
  }
  return l ? l - 1 : 0;
}

// echelle 2 : chiffres de 6x10 (compte à rebours « 05:12:33 » en 54 px).
int dessinerMini(int x, int y, const char *t, uint16_t couleur, int echelle = 1) {
  for (; *t; t++) {
    const GlypheMini *g = glypheMini(*t);
    int largeur = g ? g->largeur : 3;
    if (g) {
      for (int r = 0; r < 5; r++)
        for (int c = 0; c < largeur; c++)
          if (g->lignes[r] & (1 << (largeur - 1 - c)))
            toile->fillRect(x + c * echelle, y + r * echelle, echelle, echelle, couleur);
    }
    x += (largeur + 1) * echelle;
  }
  return x;
}

// Nombre à la française : virgule décimale (v1.10 : point en anglais).
void nombreFr(float v, int decimales, char *sortie, size_t taille) {
  snprintf(sortie, taille, "%.*f", decimales, v);
  if (langue) return;
  for (char *p = sortie; *p; p++) if (*p == '.') *p = ',';
}
