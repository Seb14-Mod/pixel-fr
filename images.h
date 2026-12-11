// Images de l'appareil (/image sur LittleFS, celles envoyées avec GeekMagic) :
// GIF animés (AnimatedGIF) et JPG (JPEGDEC). Le système de fichiers est monté
// SANS formatage : en cas d'échec, l'écran Images est simplement sauté.
#pragma once
#include <LittleFS.h>
#include <AnimatedGIF.h>
#include <JPEGDEC.h>
#include <new>

static const int MAX_IMAGES = 64;
String images[MAX_IMAGES];
int nbImages = 0;

// Les deux décodeurs ne servent JAMAIS en même temps (un JPG est décodé d'un
// coup ; un GIF ouvert est fermé avant toute autre image) : ils partagent la
// même zone de mémoire (v1.9 : 18 Ko gagnés).
// v1.18 : cette zone (24 Ko) et le tampon de fond (4 Ko) ne sont plus réservés
// en permanence : pris sur le tas à l'ouverture d'une image, rendus dès
// qu'elle est fermée (un JPG rend son décodeur aussitôt décodé). Hors des
// écrans à image, les connexions sécurisées ont ainsi 28 Ko de plus (en 1.17,
// il leur en manquait : « SSL - Memory allocation failed »).
static const size_t TAILLE_DECODEUR = sizeof(AnimatedGIF) > sizeof(JPEGDEC) ? sizeof(AnimatedGIF) : sizeof(JPEGDEC);
uint8_t *memoireDecodeur = nullptr;  // malloc : alignée sur 4 octets, suffisant sur ESP32
uint32_t nbEchecsMemoireImage = 0;   // ouvertures refusées faute de mémoire (diagnostic, /etat.json)
AnimatedGIF *gif = nullptr;  // construit dans memoireDecodeur quand un GIF est ouvert
File fichierImage;
bool gifOuvert = false;
uint32_t prochaineImageGif = 0;
int decalageX = 0, decalageY = 0;
String imageAffichee = "";
// Où l'image est décodée (v1.9) : la toile (écran Images), ou le tampon de
// fond (Bourse II, comptes à rebours), sur lequel les textes sont ensuite écrits.
uint16_t *cibleImage = nullptr;  // nullptr = la toile
uint16_t *fondImage = nullptr;   // v1.18 : sur le tas, seulement quand un fond est ouvert
inline uint16_t *tamponImage() { return cibleImage ? cibleImage : toile->getBuffer(); }

bool reserverDecodeur() {
  if (!memoireDecodeur) memoireDecodeur = (uint8_t *)malloc(TAILLE_DECODEUR);
  if (!memoireDecodeur) nbEchecsMemoireImage++;
  decodeurOccupe = memoireDecodeur != nullptr;
  return decodeurOccupe;
}

void rendreDecodeur() {
  free(memoireDecodeur);
  memoireDecodeur = nullptr;
  decodeurOccupe = false;
}

bool extensionImage(const String &nom) {
  String n = nom;
  n.toLowerCase();
  return n.endsWith(".gif") || n.endsWith(".jpg") || n.endsWith(".jpeg");
}

int listerImages() {
  nbImages = 0;
  File dossier = LittleFS.open("/image");
  if (!dossier || !dossier.isDirectory()) return 0;
  File f = dossier.openNextFile();
  while (f && nbImages < MAX_IMAGES) {
    String nom = f.name();
    int barre = nom.lastIndexOf('/');
    if (barre >= 0) nom = nom.substring(barre + 1);
    if (!f.isDirectory() && extensionImage(nom) && !nom.startsWith(IMAGES_IGNOREES)) {
      images[nbImages++] = "/image/" + nom;
    }
    f.close();
    f = dossier.openNextFile();
  }
  dossier.close();
  return nbImages;
}

// --- Accès aux fichiers pour les deux décodeurs -----------------------------

void *ouvrirFichier(const char *nom, int32_t *taille) {
  fichierImage = LittleFS.open(nom, "r");
  if (!fichierImage) return nullptr;
  *taille = fichierImage.size();
  return (void *)&fichierImage;
}

void fermerFichier(void *poignee) {
  File *f = (File *)poignee;
  if (f) f->close();
}

int32_t lireGif(GIFFILE *g, uint8_t *tampon, int32_t longueur) {
  File *f = (File *)g->fHandle;
  int32_t n = longueur;
  if ((g->iSize - g->iPos) < longueur) n = g->iSize - g->iPos - 1;  // contournement de la bibliothèque
  if (n <= 0) return 0;
  n = f->read(tampon, n);
  g->iPos = f->position();
  return n;
}

int32_t positionnerGif(GIFFILE *g, int32_t position) {
  File *f = (File *)g->fHandle;
  f->seek(position);
  g->iPos = (int32_t)f->position();
  return g->iPos;
}

int32_t lireJpeg(JPEGFILE *j, uint8_t *tampon, int32_t longueur) {
  File *f = (File *)j->fHandle;
  return f->read(tampon, longueur);
}

int32_t positionnerJpeg(JPEGFILE *j, int32_t position) {
  File *f = (File *)j->fHandle;
  return f->seek(position) ? position : -1;
}

// --- Dessin dans la toile ---------------------------------------------------

void dessinerLigneGif(GIFDRAW *d) {
  int y = d->iY + d->y + decalageY;
  if (y < 0 || y >= HAUTEUR) return;
  uint16_t *ligne = tamponImage() + y * LARGEUR;
  uint8_t *source = d->pPixels;
  uint16_t *palette = d->pPalette;
  if (d->ucDisposalMethod == 2) {  // « restaurer le fond »
    for (int x = 0; x < d->iWidth; x++) if (source[x] == d->ucTransparent) source[x] = d->ucBackground;
    d->ucHasTransparency = 0;
  }
  for (int x = 0; x < d->iWidth; x++) {
    int xx = d->iX + x + decalageX;
    if (xx < 0 || xx >= LARGEUR) continue;
    uint8_t c = source[x];
    if (d->ucHasTransparency && c == d->ucTransparent) continue;
    ligne[xx] = palette[c];
  }
}

int dessinerBlocJpeg(JPEGDRAW *d) {
  uint16_t *tampon = tamponImage();
  for (int y = 0; y < d->iHeight; y++) {
    int yy = d->y + y + decalageY;
    if (yy < 0 || yy >= HAUTEUR) continue;
    for (int x = 0; x < d->iWidth; x++) {
      int xx = d->x + x + decalageX;
      if (xx < 0 || xx >= LARGEUR) continue;
      tampon[yy * LARGEUR + xx] = d->pPixels[y * d->iWidth + x];
    }
  }
  return 1;
}

// --- Affichage --------------------------------------------------------------

void arreterImage() {
  if (gif) {
    if (gifOuvert) gif->close();
    gif->~AnimatedGIF();
    gif = nullptr;
  }
  gifOuvert = false;
  imageAffichee = "";
  rendreDecodeur();  // v1.18 : mémoire rendue
  free(fondImage);
  fondImage = nullptr;
  cibleImage = nullptr;
}

// versFond = false : sur la toile (affichée tout de suite pour un JPG) ;
// true : dans le tampon de fond (Bourse II, compte à rebours), que l'appelant
// affiche lui-même. false aussi si la mémoire manque (l'écran continue sans).
bool ouvrirImage(const String &chemin, bool versFond = false) {
  snprintf(etapeBoucle, sizeof etapeBoucle, "ouverture %s", chemin.c_str());
  arreterImage();
  if (versFond) {
    fondImage = (uint16_t *)malloc(LARGEUR * HAUTEUR * sizeof(uint16_t));
    if (!fondImage) { nbEchecsMemoireImage++; return false; }
    cibleImage = fondImage;
  }
  memset(tamponImage(), 0, LARGEUR * HAUTEUR * sizeof(uint16_t));  // noir
  if (!reserverDecodeur()) { arreterImage(); return false; }
  String n = chemin;
  n.toLowerCase();

  if (n.endsWith(".gif")) {
    gif = new (memoireDecodeur) AnimatedGIF();
    gif->begin(GIF_PALETTE_RGB565_LE);
    if (!gif->open(chemin.c_str(), ouvrirFichier, fermerFichier, lireGif, positionnerGif, dessinerLigneGif)) {
      arreterImage();
      return false;
    }
    decalageX = (LARGEUR - gif->getCanvasWidth()) / 2;
    decalageY = (HAUTEUR - gif->getCanvasHeight()) / 2;
    gifOuvert = true;
    prochaineImageGif = 0;
  } else {  // JPG : décodé d'un coup, le décodeur est rendu aussitôt
    JPEGDEC *jpeg = new (memoireDecodeur) JPEGDEC();
    bool ok = jpeg->open(chemin.c_str(), ouvrirFichier, fermerFichier, lireJpeg, positionnerJpeg, dessinerBlocJpeg);
    if (ok) {
      jpeg->setPixelType(RGB565_LITTLE_ENDIAN);
      int echelle = 0, l = jpeg->getWidth(), h = jpeg->getHeight();
      if (l > LARGEUR * 4 || h > HAUTEUR * 4) { echelle = JPEG_SCALE_EIGHTH; l /= 8; h /= 8; }
      else if (l > LARGEUR * 2 || h > HAUTEUR * 2) { echelle = JPEG_SCALE_QUARTER; l /= 4; h /= 4; }
      else if (l > LARGEUR || h > HAUTEUR) { echelle = JPEG_SCALE_HALF; l /= 2; h /= 2; }
      decalageX = (LARGEUR - l) / 2;
      decalageY = (HAUTEUR - h) / 2;
      jpeg->decode(0, 0, echelle);
      jpeg->close();
    }
    jpeg->~JPEGDEC();
    rendreDecodeur();  // v1.18 : un JPG est décodé d'un coup, le décodeur ne sert plus
    if (!ok) { arreterImage(); return false; }
    if (!versFond) afficherToile();
  }
  imageAffichee = chemin;
  return true;
}

// Image suivante d'un GIF, au rythme prévu par le fichier ; true si le
// tampon a changé (la boucle reste réactive : une image à la fois).
bool avancerGif() {
  if (!gifOuvert || millis() < prochaineImageGif) return false;
  snprintf(etapeBoucle, sizeof etapeBoucle, "gif %s", imageAffichee.c_str());
  int delai = 0;
  int r = gif->playFrame(false, &delai);
  if (r == 0) gif->reset();           // fin de l'animation : on reboucle
  else if (r < 0) { arreterImage(); return true; }
  prochaineImageGif = millis() + (delai > 10 ? delai : 100);
  return true;
}

// Écran Images : appelée à chaque tour de boucle pendant un GIF.
void avancerImage() {
  if (avancerGif() && !cibleImage) afficherToile();
}
