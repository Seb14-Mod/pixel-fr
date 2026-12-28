// Dessin des écrans : horloge, météo (3 pages), bourse (une page par action).
// Tout est dessiné sur la toile 64x32, puis afficherToile() l'envoie à l'écran.
#pragma once

static const char *const JOURS[] = {"Dim", "Lun", "Mar", "Mer", "Jeu", "Ven", "Sam"};
static const char *const MOIS[] = {"jan", "fév", "mar", "avr", "mai", "jun",
                                   "jul", "aoû", "sep", "oct", "nov", "déc"};
// v1.10 : en anglais
static const char *const JOURS_EN[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char *const MOIS_EN[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
inline const char *jourCourt(int i) { return langue ? JOURS_EN[i] : JOURS[i]; }
inline const char *moisCourt(int i) { return langue ? MOIS_EN[i] : MOIS[i]; }

void dessinerAttente(const char *titre, const char *message) {
  toile->fillScreen(NOIR);
  texteCentre(6, titre, BLANC);
  texteCentre(19, message, GRIS);
  afficherToile();
}

// --- Horloge ------------------------------------------------------------

// Heure affichée (v1.8) : 0-23, ou 1-12 en format 12 heures.
int heureAffichee(int h) {
  if (!reglages.format12h) return h;
  return h % 12 ? h % 12 : 12;
}

// « HH:MM » en grand, centré : heures, deux-points et minutes chacun dans sa
// couleur ; en 12 heures, « 9:05 » sans zéro devant, suivi d'un petit A ou P.
void dessinerHeureGrand(int y, const struct tm &t) {
  char hh[4], mm[4];
  snprintf(hh, sizeof hh, reglages.format12h ? "%d" : "%02d", heureAffichee(t.tm_hour));
  snprintf(mm, sizeof mm, "%02d", t.tm_min);
  if (reglages.afficherSecondes) {
    // v1.19 : « 14:05 » en grand avec des deux-points resserrés, puis les
    // secondes en petit (5x7), alignées en bas des grands chiffres : 63 px.
    // Grand chiffre : 10 px de large tous les 12 px ; deux-points : colonnes
    // 1-2 du glyphe, soit 4 px à partir de x + 2 en taille 2.
    char ss[4];
    snprintf(ss, sizeof ss, "%02d", t.tm_sec);
    int n = strlen(hh), largeur = 12 * n + 39;
    int x = (LARGEUR - largeur) / 2;
    dessinerTexte(x, y, hh, couleur565(reglages.couleurChiffres), 2);
    int finHeures = x + 12 * n - 3;                     // dernière colonne allumée des heures
    dessinerTexte(finHeures, y, ":", couleur565(reglages.couleurDeuxPoints), 2);  // allumé de +2 à +5
    int xm = finHeures + 8;                             // 2 px après les deux-points
    dessinerTexte(xm, y, mm, couleur565(reglages.couleurMinutes), 2);
    int xs = xm + 23;                                   // 1 px après les minutes
    dessinerTexte(xs, y + 7, ss, couleur565(reglages.couleurSecondes));
    if (reglages.format12h) dessinerMini(xs + 4, y, t.tm_hour < 12 ? "A" : "P", couleur565(reglages.couleurDeuxPoints));
    return;
  }
  int n = strlen(hh) + 3;
  int x = (LARGEUR - (n * 12 - 2 + (reglages.format12h ? 5 : 0))) / 2;
  x = dessinerTexte(x, y, hh, couleur565(reglages.couleurChiffres), 2);
  x = dessinerTexte(x, y, ":", couleur565(reglages.couleurDeuxPoints), 2);
  x = dessinerTexte(x, y, mm, couleur565(reglages.couleurMinutes), 2);
  if (reglages.format12h) dessinerMini(x, y, t.tm_hour < 12 ? "A" : "P", couleur565(reglages.couleurDeuxPoints));
}

void dessinerHorloge() {
  toile->fillScreen(NOIR);
  struct tm t;
  if (!heureLocale(t)) {
    texteCentre(3, "--:--", CYAN, 2);
    texteCentre(21, T("Heure...", "Time..."), GRIS);
  } else {
    dessinerHeureGrand(3, t);
    char date[20];
    snprintf(date, sizeof date, "%s %d %s", jourCourt(t.tm_wday), t.tm_mday, moisCourt(t.tm_mon));
    texteCentre(21, date, couleur565(reglages.couleurDate));
    toile->drawFastHLine(0, 31, (t.tm_sec + 1) * LARGEUR / 60, couleur565(reglages.couleurSecondes));  // secondes
  }
  afficherToile();
}

// --- Météo --------------------------------------------------------------

const char *directionVent(int degres) {
  static const char *const D[] = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};
  static const char *const D_EN[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};  // v1.10
  int i = ((degres + 22) / 45) % 8;
  return langue ? D_EN[i] : D[i];
}

// « 08:12 » → « 8h12 » (en anglais : « 8:12 »)
void heureCourte(const char *hhmm, char *sortie, size_t taille) {
  if (strlen(hhmm) < 5) { strlcpy(sortie, "--", taille); return; }
  snprintf(sortie, taille, langue ? "%d:%.2s" : "%dh%.2s", atoi(hhmm), hhmm + 3);
}

int jourSemaine(const char *date) {  // AAAA-MM-JJ → 0 = dimanche
  struct tm t = {};
  t.tm_year = atoi(date) - 1900;
  t.tm_mon = atoi(date + 5) - 1;
  t.tm_mday = atoi(date + 8);
  t.tm_hour = 12;
  mktime(&t);
  return t.tm_wday;
}

void ligneInfo(int y, const char *libelle, const char *valeur, uint16_t couleur) {
  int x = dessinerTexte(0, y, libelle, GRIS);
  dessinerTexte(x + 1, y, valeur, couleur);
}

// « image » = numéro d'image de l'animation (une toutes les 250 ms).
void dessinerMeteo(const Meteo &m, int page, uint32_t image) {
  toile->fillScreen(NOIR);
  char texte[24];

  if (page == 0) {  // maintenant
    // v1.13 : grande icône (22x22) et température plus petite (chiffres de
    // 6x10, ceux des comptes à rebours), à la demande d'un utilisateur ; avant :
    // icône 11x11 et température en police double (12x14).
    Conditions c = decrireMeteo(m.code);
    dessinerIconeAnimee(c.icone, 1, 0, image, 2);
    snprintf(texte, sizeof texte, "%d", (int)roundf(m.temperature));
    int largeur = largeurMini(texte) * 2 + 2 + 4;  // chiffres, espace, signe degré (4x4)
    int x = dessinerMini(24 + (40 - largeur) / 2, 6, texte, BLANC, 2);  // centrée dans x = 24 à 63
    toile->drawFastHLine(x + 1, 6, 2, BLANC);  // « ° » : petit anneau de 4x4
    toile->drawFastHLine(x + 1, 9, 2, BLANC);
    toile->drawFastVLine(x, 7, 2, BLANC);
    toile->drawFastVLine(x + 3, 7, 2, BLANC);
    texteCentre(23, c.libelle, CYAN);

  } else if (page == 1) {  // détails
    snprintf(texte, sizeof texte, "%d°%s", (int)roundf(m.ressenti), reglages.uniteTemperature ? "F" : "C");
    ligneInfo(0, T("Ress.", "Feels"), texte, BLANC);
    snprintf(texte, sizeof texte, "%d %s", (int)roundf(m.vent), directionVent(m.ventDirection));
    ligneInfo(8, T("Vent", "Wind"), texte, CYAN);
    snprintf(texte, sizeof texte, "%d %%", m.humidite);
    ligneInfo(16, "Hum.", texte, BLEU);
    if (reglages.unitePression != PRESSION_MASQUEE && m.pression > 0) {  // v1.8 : pression (baromètre)
      char n[12];
      switch (reglages.unitePression) {
        case 1: snprintf(texte, sizeof texte, "%d mmHg", (int)roundf(m.pression * 0.750062f)); break;
        case 2: nombreFr(m.pression * 0.0295300f, 2, n, sizeof n); snprintf(texte, sizeof texte, "%s inHg", n); break;
        case 3: nombreFr(m.pression / 10.0f, 1, n, sizeof n); snprintf(texte, sizeof texte, "%s kPa", n); break;
        default: snprintf(texte, sizeof texte, "%d hPa", m.pression);
      }
      texteCentre(24, texte, JAUNE);
    } else {  // lever et coucher du soleil
      char lever[8], coucher[8];
      heureCourte(m.lever, lever, sizeof lever);
      heureCourte(m.coucher, coucher, sizeof coucher);
      snprintf(texte, sizeof texte, "%s %s", lever, coucher);
      texteCentre(24, texte, JAUNE);
    }

  } else {  // 3 prochains jours, une colonne de 21 pixels chacun (0-20, 21-41, 42-62)
    for (int i = 0; i < 3; i++) {
      const JourPrevu &j = m.jours[i + 1];
      int x = i * 21;
      if (strlen(j.date) < 10) continue;
      const char *nom = jourCourt(jourSemaine(j.date));
      dessinerTexte(x + (21 - largeurTexte(nom)) / 2, 0, nom, JAUNE);
      dessinerIconeAnimee(decrireMeteo(j.code).icone, x + 5, 10, image + i * 3);  // décalées entre elles
      // « max/min » centré sous le jour, en mini police 3x5 (max orange,
      // barre grise, min cyan) : le minimum d'un jour ne peut plus se coller
      // au maximum du suivant. « 22/14 » et « -2/-5 » tiennent (19 px).
      char tmax[8], tmin[8], ensemble[20];
      snprintf(tmax, sizeof tmax, "%d", (int)roundf(j.tmax));
      snprintf(tmin, sizeof tmin, "%d", (int)roundf(j.tmin));
      snprintf(ensemble, sizeof ensemble, "%s/%s", tmax, tmin);
      if (largeurMini(ensemble) <= 21) {
        int xx = x + (21 - largeurMini(ensemble)) / 2;
        xx = dessinerMini(xx, 25, tmax, ORANGE);
        xx = dessinerMini(xx, 25, "/", GRIS);
        dessinerMini(xx, 25, tmin, CYAN);
      } else {  // cas extrême (ex. « -12/-15 ») : seulement le maximum
        dessinerMini(x + (21 - largeurMini(tmax)) / 2, 25, tmax, ORANGE);
      }
    }
  }
  afficherToile();
}

// --- Bourse -------------------------------------------------------------

constexpr uint16_t GRIS_FONCE = rgb(90, 90, 90);

// Courbe de la journée entre les lignes « haut » et « bas » : remplissage
// discret, ligne colorée, clôture de la veille en pointillés.
// v1.23 : décalée de dx (glissement), tracée sur ses « limite » premières
// colonnes seulement (courbe qui se dessine) ; les pointillés, en entier.
void dessinerCourbe(const Actif &a, int haut, int bas, uint16_t couleur, int dx = 0, int limite = LARGEUR) {
  bool avecVeille = a.veille > 0;  // sans clôture connue : ni référence ni échelle faussée
  float mini = avecVeille ? a.veille : a.courbe[0], maxi = mini;
  for (int i = 0; i < a.nbCourbe; i++) {
    if (a.courbe[i] < mini) mini = a.courbe[i];
    if (a.courbe[i] > maxi) maxi = a.courbe[i];
  }
  if (maxi - mini < maxi * 1e-6f + 1e-9f) { maxi += 1; mini -= 1; }  // courbe plate
  auto ligneDe = [&](float v) { return bas - (int)roundf((v - mini) / (maxi - mini) * (bas - haut)); };

  int y[LARGEUR];
  int n = a.nbCourbe;
  for (int x = 0; x < LARGEUR; x++) {  // valeur interpolée pour chaque colonne
    float t = (float)x * (n - 1) / (LARGEUR - 1);
    int i = (int)t;
    if (i >= n - 1) i = n - 2;
    float frac = t - i;
    y[x] = ligneDe(a.courbe[i] + (a.courbe[i + 1] - a.courbe[i]) * frac);
  }
  uint16_t fond = couleur == VERT ? rgb(0, 60, 18) : couleur == ROUGE ? rgb(70, 10, 5) : rgb(35, 35, 35);
  if (limite > LARGEUR) limite = LARGEUR;
  for (int x = 0; x < limite; x++) {
    if (y[x] < bas) toile->drawFastVLine(x + dx, y[x] + 1, bas - y[x], fond);
  }
  if (avecVeille) {
    int yVeille = ligneDe(a.veille);
    for (int x = 0; x < LARGEUR; x += 2) toile->drawPixel(x + dx, yVeille, GRIS_FONCE);
  }
  if (limite == 1) toile->drawPixel(dx, y[0], couleur);
  for (int x = 1; x < limite; x++) toile->drawLine(x - 1 + dx, y[x - 1], x + dx, y[x], couleur);
}

// Prix et devise (v1.11) : « 85,26€ » en français ; en anglais, symbole devant
// (« €85.26 », « $85.26 », « £14.88 ») ; un code comme CHF toujours après, avec
// une espace (« 85,26 CHF »). approx : signe ≈ (cours converti) devant.
bool symboleDevant(const char *unite) {
  for (const Devise &d : DEVISES) if (strcmp(d.symbole, unite) == 0) return d.devant;
  return false;
}
void formaterPrix(char *sortie, size_t taille, const char *nombre, const char *unite, bool approx, bool espace = false) {
  const char *a = approx ? "≈" : "";
  if (!unite[0]) snprintf(sortie, taille, "%s%s", a, nombre);
  else if (!symboleDevant(unite)) snprintf(sortie, taille, "%s%s %s", a, nombre, unite);
  else if (langue) snprintf(sortie, taille, "%s%s%s", a, unite, nombre);
  else snprintf(sortie, taille, "%s%s%s%s", a, nombre, espace ? " " : "", unite);
}

// Variation affichée (v1.15) : 2 décimales pour une paire de devises
// (« +0,18 % ») : elles bougent rarement de plus de 1 % par jour, et avec une
// seule décimale le dollar/euro restait souvent à « 0,0 % » (remarque
// d'utilisateur, 03/12/2026). 1 décimale pour le reste. Flèche et couleur suivent
// le chiffre affiché : tout mouvement visible est coloré.
void variationAffichee(const Actif &a, char *pourcent, size_t taille, bool &hausse, bool &baisse) {
  float seuil = a.paireDevises ? 0.005f : 0.05f;
  hausse = a.variation >= seuil;
  baisse = a.variation <= -seuil;
  nombreFr(fabsf(a.variation), a.paireDevises ? 2 : 1, pourcent, taille);
}

// --- Animations des cours (v1.23) ---------------------------------------------
// Six animations combinables (réglage « animations » de la bourse, bits ANIM_…).
// Chaque image ne dépend que de t, le temps écoulé depuis le début de la page
// (ms) : un même t donne toujours la même image (/capture.bmp?t=…).
//  - glissement : la nouvelle page pousse la précédente vers la gauche ;
//  - ligne par ligne : nom, cours, puis variation (ou courbe) arrivent l'un
//    après l'autre en tombant de 4 points ; avec le glissement : en cascade,
//    chaque ligne pousse celle d'avant ;
//  - compteur : cours et variation défilent depuis zéro, ou depuis le
//    pourcentage choisi (« départ du compteur »), en freinant fort à la fin
//    (les derniers chiffres défilent un par un) ;
//  - courbe tracée : la courbe se dessine de gauche à droite ;
//  - flèche qui bat : ▲ monte et ▼ descend d'un point (pages sans courbe) ;
//  - éclat : un reflet oblique passe sur le cours, toutes les 4 secondes.
// Rien n'est réservé en mémoire : la page est redessinée, au plus toutes les
// 40 ms pendant l'arrivée et l'éclat, puis seulement quand la flèche bouge.
// Durées ci-dessous pour la vitesse « rapide » ; le réglage « vitesse des
// animations » les multiplie (×1,5 normale, ×2,2 lente, ×3 très lente ; la
// flèche bat au plus 2 fois moins vite, l'éclat revient toutes les 4 s au moins).
constexpr int32_t ANIM_GLISSE_MS = 450, ANIM_CASCADE_MS = 140, ANIM_LIGNE_MS = 220, ANIM_CHUTE = 4,
                  ANIM_COMPTEUR_MS = 1400, ANIM_COURBE_MS = 1100, ANIM_FLECHE_MS = 450,
                  ANIM_FIN_ARRIVEE_MS = 1700, ANIM_ECLAT_DEBUT_MS = 1900, ANIM_ECLAT_PERIODE_MS = 4000,
                  ANIM_ECLAT_MS = 600;

int lenteurAnimations() { return LENTEURS_ANIMATIONS[constrain(reglages.vitesseAnimations, 0, NB_VITESSES_ANIMATIONS - 1)]; }
// Temps « rapide » équivalent à t (ms réelles depuis le début de la page)
uint32_t tempsAnime(uint32_t t) { return (uint32_t)((uint64_t)t * 100 / lenteurAnimations()); }
uint32_t demiBattementFleche() { return ANIM_FLECHE_MS * min(lenteurAnimations(), 200) / 100; }
bool arriveeEnCours(uint32_t t) { return tempsAnime(t) < (uint32_t)ANIM_FIN_ARRIVEE_MS; }

float adoucir(float f) {  // 0 → 1, rapide au début, doux à l'arrivée
  if (f <= 0) return 0;
  if (f >= 1) return 1;
  float u = 1 - f;
  return 1 - u * u * u;
}

float freiner(float f) {  // compteur : très rapide au début, très lent à la fin
  if (f <= 0) return 0;
  if (f >= 1) return 1;
  return (1 - powf(2, -10 * f)) / (1 - powf(2, -10));
}

struct EtatPage {
  int dx[3] = {0, 0, 0}, dy[3] = {0, 0, 0};  // lignes 0 nom, 1 cours, 2 variation ou courbe
  bool visible[3] = {true, true, true};
  float compteur = 1;          // fraction du cours affichée (départ choisi → 1)
  int limiteCourbe = LARGEUR;  // colonnes de la courbe déjà tracées
  int fleche = 0;              // décalage vertical de ▲ ou ▼
};

int32_t debutLigne(int i, int bits) {
  if (!(bits & ANIM_LIGNES)) return 0;
  return i * ((bits & ANIM_GLISSEMENT) ? ANIM_CASCADE_MS : ANIM_LIGNE_MS);
}

EtatPage etatAnime(uint32_t t, int bits, bool hausse, bool baisse) {
  EtatPage e;
  int32_t tt = (int32_t)tempsAnime(t);
  for (int i = 0; i < 3; i++) {
    int32_t u = tt - debutLigne(i, bits);
    if (bits & ANIM_GLISSEMENT) {
      e.dx[i] = LARGEUR - (int)lroundf(adoucir((float)u / ANIM_GLISSE_MS) * LARGEUR);
    } else if (bits & ANIM_LIGNES) {
      e.visible[i] = u >= 0;
      e.dy[i] = -(int)lroundf(ANIM_CHUTE * (1 - adoucir((float)u / ANIM_LIGNE_MS)));
    }
  }
  if (bits & ANIM_COMPTEUR) {  // fraction du cours affichée : du départ choisi à 1
    float depart = constrain(reglages.departCompteur, 0, 99) / 100.0f;
    e.compteur = depart + (1 - depart) * freiner((float)(tt - debutLigne(1, bits)) / ANIM_COMPTEUR_MS);
  }
  if (bits & ANIM_COURBE) e.limiteCourbe = (int)lroundf(adoucir((float)(tt - debutLigne(2, bits)) / ANIM_COURBE_MS) * LARGEUR);
  if ((bits & ANIM_FLECHE) && (t / demiBattementFleche()) % 2) e.fleche = hausse ? -1 : baisse ? 1 : 0;
  return e;
}

// Éclat : début et passage ralentis comme le reste, retour toutes les 4 s
// (ou plus si le passage est long). Renvoie -1 hors éclat, sinon 0 → 1.
float avanceEclat(uint32_t t) {
  if (!(reglages.animationsBourse & ANIM_ECLAT)) return -1;
  uint32_t l = lenteurAnimations(), debut = ANIM_ECLAT_DEBUT_MS * l / 100, passage = ANIM_ECLAT_MS * l / 100;
  uint32_t periode = max((uint32_t)ANIM_ECLAT_PERIODE_MS, passage + 1000);
  if (t < debut || (t - debut) % periode >= passage) return -1;
  return (float)((t - debut) % periode) / passage;
}
bool eclatEnCours(uint32_t t) { return avanceEclat(t) >= 0; }

// Reflet : bande oblique qui traverse les points du cours (couleur du prix)
// entre les lignes yHaut et yHaut + hauteur. Sur un prix blanc, reflet doré.
void dessinerEclat(uint32_t t, int yHaut, int hauteur) {
  float avance = avanceEclat(t);
  if (avance < 0) return;
  uint16_t couleur = couleur565(reglages.couleurPrixBourse);
  bool presqueBlanc = ((couleur >> 11) & 31) >= 28 && ((couleur >> 5) & 63) >= 56 && (couleur & 31) >= 28;
  uint16_t reflet = presqueBlanc ? rgb(255, 200, 60) : BLANC;
  float bx = -12 + avance * 90;
  uint16_t *p = toile->getBuffer();
  for (int y = max(0, yHaut); y < min(HAUTEUR, yHaut + hauteur); y++)
    for (int x = 0; x < LARGEUR; x++)
      if (p[y * LARGEUR + x] == couleur && fabsf(x - bx + (y - yHaut) * 0.6f) < 2.5f) p[y * LARGEUR + x] = reflet;
}


// Mise en page avec courbe : nom ; prix + variation ; courbe de la journée.
// v1.9 : couleurs du nom et du prix choisies sur la page web.
// v1.23 : animée (EtatPage) ; renvoie la ligne du haut du prix (éclat).
int composerAvecCourbe(const Actif &a, const EtatPage &e) {
  char nom[24];
  strlcpy(nom, a.nom, sizeof nom);
  tronquer(nom, LARGEUR);
  if (e.visible[0]) dessinerTexte((LARGEUR - largeurTexte(nom)) / 2 + e.dx[0], e.dy[0], nom, couleur565(reglages.couleurNomBourse));

  bool hausse, baisse;
  char pourcent[12], variation[16];
  variationAffichee(a, pourcent, sizeof pourcent, hausse, baisse);
  uint16_t couleur = hausse ? VERT : baisse ? ROUGE : GRIS;
  const char *signe = hausse ? "+" : baisse ? "-" : "";
  snprintf(variation, sizeof variation, "%s%s%%", signe, pourcent);
  // v1.8 : période autre que la journée → étiquette grise devant (« 1M +3,2% »).
  const char *periode = etiquettePeriode(reglages.boursePeriode);
  int lPeriode = periode[0] ? largeurMini(periode) + 3 : 0;
  int lVariation = lPeriode + largeurMini(variation);

  // Prix : autant de décimales que la place le permet (calculé sur le cours final).
  float absolu = fabsf(a.prix);
  int decimales = absolu >= 1000 ? 0 : absolu >= 100 ? 1 : absolu >= 1 ? 2 : 3;
  char nombre[16], prix[28];
  for (;;) {
    nombreFr(a.prix, decimales, nombre, sizeof nombre);
    formaterPrix(prix, sizeof prix, nombre, a.unite, a.converti);
    if (largeurTexte(prix) + 3 + lVariation <= LARGEUR || decimales == 0) break;
    decimales--;
  }
  bool approx = a.converti && largeurTexte(prix) + 3 + lVariation <= LARGEUR;
  if (e.compteur < 1) {  // compteur : mêmes décimales, valeurs en cours
    nombreFr(a.prix * e.compteur, decimales, nombre, sizeof nombre);
    nombreFr(fabsf(a.variation * e.compteur), a.paireDevises ? 2 : 1, pourcent, sizeof pourcent);
    snprintf(variation, sizeof variation, "%s%s%%", signe, pourcent);
  }
  formaterPrix(prix, sizeof prix, nombre, a.unite, approx);
  if (e.visible[1]) {
    dessinerTexte(e.dx[1], 8 + e.dy[1], prix, couleur565(reglages.couleurPrixBourse));
    if (lPeriode) dessinerMini(LARGEUR - lVariation + e.dx[1], 9 + e.dy[1], periode, GRIS);
    dessinerMini(LARGEUR - lVariation + lPeriode + e.dx[1], 9 + e.dy[1], variation, couleur);
  }
  if (e.visible[2]) dessinerCourbe(a, 17, 31, couleur, e.dx[2], e.limiteCourbe);
  return 8;
}

// Les trois lignes d'une page sans courbe : nom, prix en grand, variation.
// v1.9 : partagées avec la Bourse II, qui les écrit sur une image de fond.
// v1.23 : compteur < 1 → cours et variation en cours de défilement (mêmes
// décimales et même taille que le cours final ; composerLignes les cale à
// droite de la place du texte final : le texte ne saute pas).
struct LigneTexte { int y; char t[32]; uint16_t couleur; uint8_t taille; };

void lignesActif(const Actif &a, LigneTexte l[3], float compteur = 1) {
  strlcpy(l[0].t, a.nom, sizeof l[0].t);
  tronquer(l[0].t, LARGEUR);
  l[0].y = 0;
  l[0].couleur = couleur565(reglages.couleurNomBourse);
  l[0].taille = 1;

  float v = a.prix * compteur, absolu = fabsf(a.prix);
  int decimales = absolu >= 1000 ? 0 : absolu >= 10 ? 1 : absolu >= 1 ? 2 : 3;
  char nombre[16];
  nombreFr(a.prix, decimales, nombre, sizeof nombre);
  formaterPrix(l[1].t, sizeof l[1].t, nombre, a.unite, false);
  l[1].couleur = couleur565(reglages.couleurPrixBourse);
  if (largeurTexte(l[1].t, 2) <= LARGEUR) {
    nombreFr(v, decimales, nombre, sizeof nombre);
    formaterPrix(l[1].t, sizeof l[1].t, nombre, a.unite, false);
    l[1].y = 10;
    l[1].taille = 2;
  } else {  // trop large en grand : petit caractère, deux décimales
    nombreFr(v, absolu >= 1000 ? 0 : 2, nombre, sizeof nombre);
    formaterPrix(l[1].t, sizeof l[1].t, nombre, a.unite, false, true);
    l[1].y = 13;
    l[1].taille = 1;
  }

  bool hausse, baisse;
  char pourcent[12];
  variationAffichee(a, pourcent, sizeof pourcent, hausse, baisse);
  if (compteur < 1) nombreFr(fabsf(a.variation * compteur), a.paireDevises ? 2 : 1, pourcent, sizeof pourcent);
  const char *fleche = hausse ? "▲" : baisse ? "▼" : "=", *signe = hausse ? "+" : baisse ? "-" : "";
  const char *periode = etiquettePeriode(reglages.boursePeriode);  // v1.8, ex. « 1M »
  if (periode[0]) {  // « ▲ +3,2% 1M », sans espace ni ≈ si la place manque
    snprintf(l[2].t, sizeof l[2].t, "%s %s%s%% %s%s", fleche, signe, pourcent, periode, a.converti ? " ≈" : "");
    if (largeurTexte(l[2].t) > LARGEUR) snprintf(l[2].t, sizeof l[2].t, "%s%s%s%% %s", fleche, signe, pourcent, periode);
  } else {
    snprintf(l[2].t, sizeof l[2].t, "%s %s%s %%%s", fleche, signe, pourcent, a.converti ? " ≈" : "");
  }
  l[2].y = 25;
  l[2].couleur = hausse ? VERT : baisse ? ROUGE : GRIS;
  l[2].taille = 1;
}

// Un texte dont le premier caractère (la flèche) est décalé verticalement.
void ecrireLigne(const char *t, int x, int y, uint16_t couleur, uint8_t taille, int decalPremier) {
  if (!decalPremier) { dessinerTexte(x, y, t, couleur, taille); return; }
  uint32_t u = lireUtf8(t);  // avance t d'un caractère
  dessinerCaractere(x, y + decalPremier, u, couleur, taille);
  dessinerTexte(x + 6 * taille, y, t, couleur, taille);
}

// Mise en page sans courbe ; contour = Bourse II (v1.9) : chaque texte a un
// contour noir d'un pixel pour rester lisible quelle que soit l'image.
// Renvoie la ligne du haut du prix et sa hauteur (éclat).
int composerLignes(const Actif &a, const EtatPage &e, bool contour, int &hauteurPrix) {
  LigneTexte l[3], final[3];
  lignesActif(a, l, e.compteur);
  lignesActif(a, final);
  int x[3], y[3];
  for (int i = 0; i < 3; i++) {  // centré comme le texte final, calé à sa droite
    int lf = largeurTexte(final[i].t, final[i].taille);
    x[i] = (LARGEUR - lf) / 2 + lf - largeurTexte(l[i].t, l[i].taille) + e.dx[i];
    y[i] = l[i].y + e.dy[i];
  }
  if (contour)  // d'abord tous les contours, puis tous les textes
    for (int i = 0; i < 3; i++) {
      if (!e.visible[i]) continue;
      for (int oy = -1; oy <= 1; oy++)
        for (int ox = -1; ox <= 1; ox++)
          if (ox || oy) ecrireLigne(l[i].t, x[i] + ox, y[i] + oy, NOIR, l[i].taille, i == 2 ? e.fleche : 0);
    }
  for (int i = 0; i < 3; i++)
    if (e.visible[i]) ecrireLigne(l[i].t, x[i], y[i], l[i].couleur, l[i].taille, i == 2 ? e.fleche : 0);
  hauteurPrix = 7 * l[1].taille;
  return l[1].y;
}

// Image complète d'une page de bourse à l'instant t (v1.23) : fond (noir, ou
// image assombrie de moitié pour la Bourse II), page précédente poussée par le
// glissement, page actuelle, éclat. Puis afficherToile() (sauf capture).
void composerBourse(const Actif &a, const Actif *precedent, uint32_t t, bool bourse2, const uint16_t *fond) {
  uint16_t *p = toile->getBuffer();
  if (bourse2 && fond) for (int i = 0; i < LARGEUR * HAUTEUR; i++) p[i] = (fond[i] >> 1) & 0x7BEF;  // chaque couleur divisée par 2
  else toile->fillScreen(NOIR);
  int bits = reglages.animationsBourse;
  bool hausse, baisse;
  char inutile[12];
  variationAffichee(a, inutile, sizeof inutile, hausse, baisse);
  EtatPage e = etatAnime(t, bits, hausse, baisse);
  auto composer = [&](const Actif &x, const EtatPage &ep, int &hauteur) {
    if (!bourse2 && reglages.graphiqueBourse && x.nbCourbe >= 2) { hauteur = 8; return composerAvecCourbe(x, ep); }
    return composerLignes(x, ep, bourse2, hauteur);
  };
  int hauteur = 0;
  if (precedent && (bits & ANIM_GLISSEMENT) && e.dx[2] > 0) {
    EtatPage ep;  // complète, poussée ligne à ligne par la nouvelle
    for (int i = 0; i < 3; i++) ep.dx[i] = e.dx[i] - LARGEUR;
    composer(*precedent, ep, hauteur);
  }
  int yPrix = composer(a, e, hauteur);
  dessinerEclat(t, yPrix, hauteur);
}

// --- Couleurs animées (v1.4) -------------------------------------------------

uint16_t arcEnCiel(int teinte) {  // teinte en degrés, saturation et éclat maximum
  teinte %= 360;
  if (teinte < 0) teinte += 360;
  int x = (teinte % 60) * 255 / 60;
  switch (teinte / 60) {
    case 0: return rgb(255, x, 0);
    case 1: return rgb(255 - x, 255, 0);
    case 2: return rgb(0, 255, x);
    case 3: return rgb(0, 255 - x, 255);
    case 4: return rgb(x, 0, 255);
    default: return rgb(255, 0, 255 - x);
  }
}

// --- Message défilant (v1.4) -------------------------------------------------
// Grands caractères (taille 2 : 12 px par lettre, 5 lettres visibles), centrés
// en hauteur ; x = position de la première lettre (de 64 à -largeur).

static const uint16_t COULEURS_MESSAGE[] = {BLANC, JAUNE, CYAN, VERT, ORANGE, ROUGE};

// cadre (v1.7, notifications) : bordure qui clignote autour du texte.
void dessinerMessage(const char *t, int x, int couleur, uint32_t ms, bool cadre = false) {
  toile->fillScreen(NOIR);
  if (cadre && (ms / 300) % 2 == 0) {
    uint16_t c = couleur >= COULEUR_ARC_EN_CIEL ? arcEnCiel(ms / 5) : COULEURS_MESSAGE[couleur];
    toile->drawRect(0, 0, LARGEUR, HAUTEUR, c);
    toile->drawRect(1, 1, LARGEUR - 2, HAUTEUR - 2, c);
  }
  for (int i = 0; *t && x < LARGEUR; i++, x += 12) {
    uint32_t u = lireUtf8(t);
    if (x <= -12) continue;
    uint16_t c = couleur >= COULEUR_ARC_EN_CIEL ? arcEnCiel(i * 30 - (int)(ms / 8)) : COULEURS_MESSAGE[couleur];
    dessinerCaractere(x, 9, u, c, 2);
  }
  afficherToile();
}

// --- Compte à rebours (v1.4) ------------------------------------------------

enum SituationCompte { COMPTE_A_VENIR, COMPTE_JOUR_J, COMPTE_TERMINE, COMPTE_SANS_HEURE };

time_t instantLocal(int annee, int mois, int jour, int heure, int minute) {
  struct tm t = {};
  t.tm_year = annee - 1900;
  t.tm_mon = mois - 1;
  t.tm_mday = jour;  // mktime corrige le débordement (jour + 1 en fin de mois)
  t.tm_hour = heure;
  t.tm_min = minute;
  t.tm_isdst = -1;   // heure d'été déterminée par mktime
  return mktime(&t);
}

// À venir (reste = secondes jusqu'à l'échéance), jour J (de l'échéance à
// minuit), terminé, ou heure pas encore connue. Un compte annuel repart
// l'année suivante le lendemain de son jour J.
SituationCompte situationCompte(const CompteRebours &c, long &reste) {
  time_t maintenant = time(nullptr);
  if (maintenant < 1700000000) return COMPTE_SANS_HEURE;
  int annee = c.annee;
  if (c.annuel) {
    struct tm t;
    localtime_r(&maintenant, &t);
    annee = t.tm_year + 1900 - 1;
    while (instantLocal(annee, c.mois, c.jour + 1, 0, 0) <= maintenant) annee++;
  }
  time_t cible = instantLocal(annee, c.mois, c.jour, c.heure, c.minute);
  if (maintenant < cible) {
    reste = (long)(cible - maintenant);
    return COMPTE_A_VENIR;
  }
  return maintenant < instantLocal(annee, c.mois, c.jour + 1, 0, 0) ? COMPTE_JOUR_J : COMPTE_TERMINE;
}

// v1.14 : couleur choisie pour un compte (liste NOMS_COULEURS) ; arc-en-ciel =
// une teinte par lettre, qui tourne avec le temps des effets.
uint16_t couleurCompte(int couleur, int lettre, uint32_t tempsEffets) {
  return couleur >= COULEUR_ARC_EN_CIEL ? arcEnCiel(lettre * 30 - (int)(tempsEffets / 8)) : COULEURS_MESSAGE[couleur];
}

// Texte d'un compte, lettre par lettre (arc-en-ciel) ; noir = passe du contour.
void texteCompte(int x, int y, const char *t, int couleur, uint32_t tempsEffets, uint8_t taille, bool noir) {
  for (int i = 0; *t; i++, x += 6 * taille) dessinerCaractere(x, y, lireUtf8(t), noir ? NOIR : couleurCompte(couleur, i, tempsEffets), taille);
}

// Chiffres 6x10 (mini police doublée), un par un pour l'arc-en-ciel.
void chiffresCompte(int x, int y, const char *t, int couleur, uint32_t tempsEffets, bool noir) {
  char un[2] = {0, 0};
  for (int i = 0; t[i]; i++) {
    un[0] = t[i];
    x = dessinerMini(x, y, un, noir ? NOIR : couleurCompte(couleur, i, tempsEffets), 2);
  }
}

// Sur une image de fond : chaque texte d'abord en noir décalé d'un pixel dans
// les 8 directions (contour), puis en couleur par-dessus. dessiner(dx, dy, noir).
template <typename F> void avecContour(bool contour, F dessiner) {
  if (contour)
    for (int dy = -1; dy <= 1; dy++)
      for (int dx = -1; dx <= 1; dx++)
        if (dx || dy) dessiner(dx, dy, true);
  dessiner(0, 0, false);
}

// Vitesse des effets (v1.14) : lente = moitié, normale, rapide = double.
static const uint8_t MULT_VITESSE_EFFETS[] = {1, 2, 4};

// fond (v1.14) : image 64x32 du compte, assombrie de moitié comme pour la
// Bourse II ; nullptr = fond noir.
void dessinerCompte(const CompteRebours &c, SituationCompte s, long reste, uint32_t ms, const uint16_t *fond = nullptr) {
  uint32_t te = (uint32_t)((uint64_t)ms * MULT_VITESSE_EFFETS[c.vitesse] / 2);  // temps des effets
  bool contour = fond != nullptr;
  if (fond) {
    uint16_t *t = toile->getBuffer();
    for (int i = 0; i < LARGEUR * HAUTEUR; i++) t[i] = (fond[i] >> 1) & 0x7BEF;  // chaque couleur divisée par 2
  } else {
    toile->fillScreen(NOIR);
  }

  if (s == COMPTE_JOUR_J) {  // étincelles qui scintillent (sous le texte)
    uint32_t graine = te / 150;
    for (uint32_t k = 0; k < 16; k++) {
      uint32_t h = (graine * 16 + k) * 2654435761u;
      h ^= h >> 15;
      toile->drawPixel((h >> 3) % LARGEUR, 9 + (h >> 11) % 23, arcEnCiel((h >> 19) % 360));
    }
  }

  // Nom en haut : centré, ou défilant s'il dépasse la largeur de l'écran.
  int l = largeurTexte(c.nom);
  avecContour(contour, [&](int dx, int dy, bool noir) {
    if (l <= LARGEUR) {
      texteCompte((LARGEUR - l) / 2 + dx, dy, c.nom, c.couleurNom, te, 1, noir);
    } else {
      int boucle = l + 24, d = (te / 40) % boucle;
      texteCompte(-d + dx, dy, c.nom, c.couleurNom, te, 1, noir);
      texteCompte(boucle - d + dx, dy, c.nom, c.couleurNom, te, 1, noir);
    }
  });

  if (s == COMPTE_JOUR_J) {
    // « Jour J » (« D-Day » en anglais) en grand, lettres resserrées (11 px,
    // espace de 5) pour tenir dans l'écran ; centré selon sa largeur réelle.
    // Toujours en arc-en-ciel : c'est la fête.
    const char *jj = T("Jour J", "D-Day");
    int largeur = -1;
    for (const char *p = jj; *p;) largeur += lireUtf8(p) == ' ' ? 5 : 11;
    avecContour(contour, [&](int dx, int dy, bool noir) {
      int x = (LARGEUR - largeur) / 2 + dx;
      const char *p = jj;
      for (int i = 0; *p; i++) {
        uint32_t u = lireUtf8(p);
        dessinerCaractere(x, 12 + dy, u, noir ? NOIR : arcEnCiel(i * 50 - (int)(te / 6)), 2);
        x += u == ' ' ? 5 : 11;
      }
    });
  } else {
    long jours = reste / 86400, sec = reste % 86400;
    char hms[12], txt[16];
    snprintf(hms, sizeof hms, "%02ld:%02ld:%02ld", sec / 3600, (sec / 60) % 60, sec % 60);
    if (jours >= 1) {
      snprintf(txt, sizeof txt, langue ? "D-%ld" : "J-%ld", jours);
      uint8_t taille = largeurTexte(txt, 2) <= LARGEUR ? 2 : 1;
      int x = (LARGEUR - largeurTexte(txt, taille)) / 2, y = taille == 2 ? 9 : 12;
      avecContour(contour, [&](int dx, int dy, bool noir) { texteCompte(x + dx, y + dy, txt, c.couleur, te, taille, noir); });
      int xh = (LARGEUR - largeurTexte(hms)) / 2;
      avecContour(contour, [&](int dx, int dy, bool noir) { dessinerTexte(xh + dx, 25 + dy, hms, noir ? NOIR : GRIS); });
    } else {  // dernier jour : heures, minutes, secondes en grands chiffres
      // orange pendant la dernière heure, si la couleur est celle d'origine (cyan)
      int couleur = reste < 3600 && c.couleur == COULEUR_DECOMPTE ? 4 : c.couleur;
      int x = (LARGEUR - largeurMini(hms) * 2) / 2;
      avecContour(contour, [&](int dx, int dy, bool noir) { chiffresCompte(x + dx, 11 + dy, hms, couleur, te, noir); });
      if (c.heure || c.minute) snprintf(txt, sizeof txt, langue ? "at %02d:%02d" : "à %02dh%02d", c.heure, c.minute);
      else strlcpy(txt, T("à minuit", "midnight"), sizeof txt);  // « at midnight » : 65 px, trop large
      int xt = (LARGEUR - largeurTexte(txt)) / 2;
      avecContour(contour, [&](int dx, int dy, bool noir) { dessinerTexte(xt + dx, 25 + dy, txt, noir ? NOIR : GRIS); });
    }
  }
  afficherToile();
}
