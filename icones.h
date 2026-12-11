// Icônes météo 11x11 ANIMÉES (depuis la version 1.3) et descriptions en français.
// Lettres des motifs : Y jaune, W blanc, G gris, B bleu ; « . » = transparent.
// L'animation avance d'une image toutes les 250 ms (paramètre « image »).
#pragma once

static const char *const SOLEIL_COEUR[11] = {
  "...........", "...........", "...........", "....YYY....", "...YYYYY...", "...YYYYY...",
  "...YYYYY...", "....YYY....", "...........", "...........", "..........."};
static const char *const SOLEIL_RAYONS_DROITS[11] = {
  ".....Y.....", ".....Y.....", "...........", "...........", "...........", "YY.......YY",
  "...........", "...........", "...........", ".....Y.....", ".....Y....."};
static const char *const SOLEIL_RAYONS_OBLIQUES[11] = {
  "...........", ".Y.......Y.", "..Y.....Y..", "...........", "...........", "...........",
  "...........", "...........", "..Y.....Y..", ".Y.......Y.", "..........."};
static const char *const ICONE_NUAGE[11] = {
  "...........", "...........", "....GGG....", "...GGGGG...", ".GGGGGGGGG.", "GGGGGGGGGGG",
  "GGGGGGGGGGG", ".GGGGGGGGG.", "...........", "...........", "..........."};
static const char *const ICONE_ECLAIRCIE[11] = {
  "..YYY......", ".YYYYY.....", ".YYYYY.....", ".YYWWW.....", "..WWWWW....", ".WWWWWWWW..",
  "WWWWWWWWWW.", "WWWWWWWWWW.", ".WWWWWWWW..", "...........", "..........."};
static const char *const ICONE_PLUIE[11] = {
  "....GGG....", "...GGGGG...", ".GGGGGGGGG.", "GGGGGGGGGGG", ".GGGGGGGGG.", "...........",
  ".B..B..B...", "..B..B..B..", ".B..B..B...", "..B..B..B..", "..........."};
static const char *const ICONE_NEIGE[11] = {
  "....GGG....", "...GGGGG...", ".GGGGGGGGG.", "GGGGGGGGGGG", ".GGGGGGGGG.", "...........",
  ".W..W..W...", "...........", "..W..W..W..", "...........", ".W..W..W..."};
static const char *const ICONE_ORAGE[11] = {
  "....GGG....", "...GGGGG...", ".GGGGGGGGG.", "GGGGGGGGGGG", ".GGGGGGGGG.", "....YY.....",
  "...YY......", "..YYYY.....", "....YY.....", "...YY......", "...Y......."};
static const char *const ICONE_BROUILLARD[11] = {
  "...........", ".GGGGGGGG..", "...........", "GGGGGGGGGG.", "...........", "..GGGGGGGGG",
  "...........", ".GGGGGGGG..", "...........", "...GGGGGGG.", "..........."};

enum TypeIcone { I_SOLEIL, I_ECLAIRCIE, I_NUAGE, I_PLUIE, I_NEIGE, I_ORAGE, I_BROUILLARD };

uint16_t couleurLettre(char c) {
  switch (c) {
    case 'Y': return JAUNE;
    case 'W': return BLANC;
    case 'G': return GRIS;
    case 'B': return BLEU;
    default: return NOIR;
  }
}

// v1.13 : « e » = échelle (2 : icône de 22x22, chaque point du motif devient
// un carré de 2x2 ; page « maintenant » de la météo).
inline void pointIcone(int x, int y, int c, int r, int e, uint16_t couleur) {
  if (e == 1) toile->drawPixel(x + c, y + r, couleur);
  else toile->fillRect(x + c * e, y + r * e, e, e, couleur);
}

// Dessine les pixels du motif dont la lettre figure dans « lettres »
// (nullptr = toutes), décalés de dx.
void dessinerMotif(const char *const *motif, int x, int y, const char *lettres = nullptr, int dx = 0, int e = 1) {
  for (int r = 0; r < 11; r++) {
    for (int c = 0; c < 11; c++) {
      char l = motif[r][c];
      if (l == '.' || (lettres && !strchr(lettres, l))) continue;
      pointIcone(x, y, c + dx, r, e, couleurLettre(l));
    }
  }
}

// Gouttes ou flocons : les pixels de « lettre » situés sous le nuage (lignes
// 6 à 10) descendent d'une ligne par étape, en boucle.
void dessinerChute(const char *const *motif, char lettre, int x, int y, uint32_t etape, int e = 1) {
  for (int r = 6; r < 11; r++) {
    for (int c = 0; c < 11; c++) {
      if (motif[r][c] != lettre) continue;
      int rr = 6 + (int)((r - 6 + etape) % 5);
      pointIcone(x, y, c, rr, e, couleurLettre(lettre));
    }
  }
}

// Petit balancement horizontal : 0, +1, 0, -1…
int balancement(uint32_t etape) {
  switch (etape % 4) { case 1: return 1; case 3: return -1; default: return 0; }
}

void dessinerIconeAnimee(TypeIcone type, int x, int y, uint32_t image, int e = 1) {
  switch (type) {
    case I_SOLEIL:
      dessinerMotif(SOLEIL_COEUR, x, y, nullptr, 0, e);
      dessinerMotif((image / 2) % 2 ? SOLEIL_RAYONS_OBLIQUES : SOLEIL_RAYONS_DROITS, x, y, nullptr, 0, e);
      break;
    case I_ECLAIRCIE:
      dessinerMotif(ICONE_ECLAIRCIE, x, y, "Y", 0, e);
      dessinerMotif(ICONE_ECLAIRCIE, x, y, "W", balancement(image / 4), e);
      break;
    case I_NUAGE:
      dessinerMotif(ICONE_NUAGE, x, y, "G", balancement(image / 4), e);
      break;
    case I_PLUIE:
      dessinerMotif(ICONE_PLUIE, x, y, "G", 0, e);
      dessinerChute(ICONE_PLUIE, 'B', x, y, image, e);
      break;
    case I_NEIGE:
      dessinerMotif(ICONE_NEIGE, x, y, "G", 0, e);
      dessinerChute(ICONE_NEIGE, 'W', x, y, image / 2, e);  // plus lent que la pluie
      break;
    case I_ORAGE:
      dessinerMotif(ICONE_ORAGE, x, y, "G", 0, e);
      if (image % 6 == 0 || image % 6 == 2) dessinerMotif(ICONE_ORAGE, x, y, "Y", 0, e);  // éclair qui clignote
      break;
    case I_BROUILLARD: {
      int d = (image / 3) % 2;
      for (int r = 0; r < 11; r++) {  // une bande sur deux glisse à droite, l'autre à gauche
        int dx = ((r / 2) % 2) ? d : -d;
        for (int c = 0; c < 11; c++)
          if (ICONE_BROUILLARD[r][c] == 'G') pointIcone(x, y, c + dx, r, e, GRIS);
      }
      break;
    }
  }
}

struct Conditions {
  TypeIcone icone;
  const char *libelle;  // 10 caractères au plus (largeur de l'écran)
};

// Codes météo WMO (Open-Meteo) → icône + description (française ou anglaise, v1.10).
Conditions decrireMeteo(int code) {
  if (code == 0) return {I_SOLEIL, T("Dégagé", "Clear")};
  if (code == 1) return {I_ECLAIRCIE, T("Éclaircies", "Fair")};
  if (code == 2) return {I_ECLAIRCIE, T("Nuageux", "Cloudy")};
  if (code == 3) return {I_NUAGE, T("Couvert", "Overcast")};
  if (code <= 48) return {I_BROUILLARD, T("Brouillard", "Fog")};
  if (code <= 57) return {I_PLUIE, T("Bruine", "Drizzle")};
  if (code <= 67) return {I_PLUIE, T("Pluie", "Rain")};
  if (code <= 77) return {I_NEIGE, T("Neige", "Snow")};
  if (code <= 82) return {I_PLUIE, T("Averses", "Showers")};
  if (code <= 86) return {I_NEIGE, T("Neige", "Snow")};
  return {I_ORAGE, T("Orage", "Storm")};
}
