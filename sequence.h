// Enchaînement des écrans selon l'ordre des réglages : chaque écran a une ou
// plusieurs pages ; un écran sans contenu (pas encore de météo, aucune
// image…) est sauté. L'horloge sert de secours si rien d'autre ne s'affiche.
#pragma once

int positionOrdre = 0;
int sousPage = 0;
int typeAffiche = ECRAN_HORLOGE;
uint32_t debutPage = 0;
uint32_t dureePage = 0;
int derniereSeconde = -1;
int prochaineImage = 0;
int cyclesTermines = 0;  // tours complets de l'ordre des écrans (sert à la validation)

// Météo animée : copie des données de la page affichée, redessinée toutes les 250 ms.
static const uint32_t PERIODE_ANIMATION_MS = 250;
Meteo meteoAffichee;
uint32_t dernierDessinMeteo = 0;

// Message défilant : redessiné à chaque déplacement d'un pixel.
int dernierXMessage = 0;
// v1.17 : message en cours, infos du moment déjà remplacées ({heure} → 14h05…)
char messageAffiche[MAX_CARACTERES_MESSAGE * 3 + 200];
int couleurMessage = 0, vitesseMessage = 1;
// Compte à rebours : redessiné toutes les 50 ms (secondes, nom défilant, étincelles).
static const uint32_t PERIODE_COMPTE_MS = 50;
uint32_t dernierDessinCompte = 0;

// Horloge : style de la page en cours (v1.5) ; « alterner » change à chaque passage.
int styleHorloge = STYLE_CLASSIQUE;
int prochainStyle = 0;
uint32_t dernierDessinHorloge = 0;

void dessinerHorlogeSelonStyle() {
  dernierDessinHorloge = millis();
  if (styleHorloge == STYLE_BLOCS) dessinerHorlogeBlocs();
  else if (styleHorloge == STYLE_MORPHING) dessinerHorlogeMorphing();
  else if (styleHorloge == STYLE_METEO) dessinerHorlogeMeteo();
  else dessinerHorloge();
}

// Éphéméride (v1.7) : redessinée toutes les 50 ms (textes qui défilent).
uint32_t dernierDessinEphemeride = 0;

// Bourse II (v1.9) : cours de la page en cours, écrits sur l'image de fond.
// v1.23 : aussi pour la Bourse, et la page d'avant du même écran (glissement).
Actif actifAffiche, actifPrecedent;
bool avecPrecedent = false;
uint32_t dernierDessinBourse = 0;
int dernierePhaseFleche = 0;

// Page de bourse affichée, à l'instant t de son animation (ecrans.h) ;
// afficher = false : seulement sur la toile (capture d'un instant précis).
void dessinerBourseAffichee(uint32_t t, bool afficher = true) {
  bool bourse2 = typeAffiche == ECRAN_BOURSE2;
  composerBourse(actifAffiche, avecPrecedent ? &actifPrecedent : nullptr, t, bourse2, bourse2 ? fondImage : nullptr);
  if (afficher) afficherToile();
}

// Redessine la page pendant son animation : toutes les 40 ms pendant l'arrivée
// et l'éclat, sinon seulement quand la flèche change de position.
void animerBourse() {
  int bits = reglages.animationsBourse;
  if (!bits || millis() - dernierDessinBourse < 40) return;
  uint32_t t = millis() - debutPage;
  int phase = (bits & ANIM_FLECHE) ? (t / demiBattementFleche()) % 2 : 0;
  bool bouge = arriveeEnCours(t) || eclatEnCours(t) || eclatEnCours(t - 80) || phase != dernierePhaseFleche;
  if (!bouge) return;
  dernierePhaseFleche = phase;
  dernierDessinBourse = millis();
  dessinerBourseAffichee(t);
}

// Image de fond (Bourse II, et comptes à rebours depuis la v1.14), décodée dans
// fondImage (un seul tampon de 64x32, pris sur le tas à l'ouverture depuis la
// v1.18 : les deux écrans ne s'affichent jamais ensemble). Déjà ouverte : le
// GIF continue sans recommencer. false = fond noir (aussi si la mémoire manque).
// v1.23 : fixe (Bourse II) = un GIF n'y montre que sa première image, le
// décodeur est rendu aussitôt (décision du 16/12/2026 : la mémoire ne
// permet pas d'animer le fond ET de charger les cours).
bool fondCompte = false;  // le compte affiché a une image de fond lisible
bool preparerFond(const char *nom, bool fixe = false) {
  if (!nom[0]) { arreterImage(); return false; }
  String chemin = String("/image/") + nom;
  if (imageAffichee == chemin && (fondImage || fondFige)) return true;
  // v1.23 : pas d'ouverture pendant une mise à jour (le décodeur et le tampon
  // de fond lui prendraient 28 Ko) : fond noir pour l'instant, l'image s'ouvre
  // 3 s après la fin des connexions (gererSequence).
  if (connexionsEnCours || connexionDemandee) {
    arreterImage();
    imageAffichee = chemin;
    fondFige = true;
    return true;
  }
  // illisible, supprimée, ou mémoire momentanément insuffisante (v1.18) : fond noir
  if (!systemeFichiersOk) { arreterImage(); return false; }
  if (!ouvrirImage(chemin, true, fixe)) {
    if (imageRepoussee) return true;  // mise à jour commencée entre-temps : fond noir, ouvert après
    arreterImage();
    return false;
  }
  avancerGif();  // première image d'un GIF animé (déjà décodée si fixe)
  return true;
}

// Interruptions (v1.7) : notification envoyée par /notifier, alerte pluie
// (au plus toutes les 2 minutes, entre deux écrans).
static const uint32_t ECART_ALERTES_PLUIE_MS = 120000;
static const uint32_t DUREE_ALERTE_PLUIE_MS = 7000;
uint32_t derniereAlertePluie = 0;
bool alertePluieDejaMontree = false;
int minutesPluie = 0;
float intensitePluie = 0;
uint32_t dernierDessinInterruption = 0;

// v1.12 : écran d'installation, tant que le point d'accès de configuration est
// actif. Aucun téléphone connecté : nom du réseau et code, affichés sans
// limite de temps (avec 5 s par page, on n'avait pas le temps de taper le code,
// essai du 26/11/2026) ; un téléphone connecté : adresse de la page.
int pageInstallation = -1;
bool installationAffichee = false;

// Texte serré (points sur 3 pixels au lieu de 6) : « 192.168.4.1 » tient en 57 px.
void texteSerreCentre(int y, const char *t, uint16_t couleur) {
  int l = 0;
  for (const char *c = t; *c; c++) l += *c == '.' ? 3 : 6;
  int x = (LARGEUR - l + 1) / 2;
  for (const char *c = t; *c; c++) {
    if (*c == '.') { toile->drawChar(x - 1, y, '.', couleur, couleur, 1); x += 3; }
    else { toile->drawChar(x, y, *c, couleur, couleur, 1); x += 6; }
  }
}

void dessinerInstallation() {
  static uint32_t dernierDessin = 0;
  // vérifiée et redessinée deux fois par seconde (un clic sur le bouton ne la
  // remplace donc pas longtemps)
  if (installationAffichee && millis() - dernierDessin < 500) return;
  int page = WiFi.softAPgetStationNum() > 0 ? 1 : 0;
  installationAffichee = true;
  pageInstallation = page;
  dernierDessin = millis();
  toile->fillScreen(NOIR);
  if (page == 0) {
    texteCentre(0, "WiFi", CYAN);
    texteCentre(8, nomPointAcces, BLANC);
    texteCentre(16, T("Code", "Password"), CYAN);
    texteCentre(24, codePointAcces, JAUNE);
  } else {
    texteCentre(5, T("Réglages :", "Settings:"), CYAN);
    texteSerreCentre(19, WiFi.softAPIP().toString().c_str(), BLANC);
  }
  afficherToile();
}

const char *nomEcranAffiche() {
  if (modeSecours) return "installation WiFi";
  switch (typeAffiche) {
    case ECRAN_METEO: return "météo";
    case ECRAN_BOURSE: return "bourse";
    case ECRAN_BOURSE2: return "bourse II";
    case ECRAN_IMAGES: return "images";
    case ECRAN_MESSAGE: return "message";
    case ECRAN_COMPTE: return "compte à rebours";
    case ECRAN_EPHEMERIDE: return "éphéméride";
    case ECRAN_NOTIFICATION: return "notification";
    case ECRAN_PLUIE: return "alerte pluie";
    default:
      return styleHorloge == STYLE_BLOCS ? "horloge blocs" : styleHorloge == STYLE_MORPHING ? "horloge morphing"
           : styleHorloge == STYLE_METEO ? "horloge météo" : "horloge";
  }
}

// Position du texte d'une notification : il repasse « passages » fois.
int positionNotification() {
  const Notification &n = notifications[0];
  int boucle = LARGEUR + largeurTexte(n.texte, 2);
  return LARGEUR - (int)(((millis() - debutPage) * VITESSES_PX_S[1] / 1000) % boucle);
}

bool commencerNotification() {
  if (nbNotifications == 0) return false;
  arreterImage();
  const Notification &n = notifications[0];
  typeAffiche = ECRAN_NOTIFICATION;
  dureePage = (uint32_t)n.passages * (LARGEUR + largeurTexte(n.texte, 2)) * 1000UL / VITESSES_PX_S[1] + 300;
  debutPage = millis();
  dernierXMessage = LARGEUR;
  dessinerMessage(n.texte, LARGEUR, n.couleur, millis(), true);
  return true;
}

// demo : exemple demandé depuis la page web (« Pluie dans 20 min », modérée).
bool commencerAlertePluie(bool demo = false) {
  if (!demo) {
    if (!reglages.alertePluie) return false;
    if (alertePluieDejaMontree && millis() - derniereAlertePluie < ECART_ALERTES_PLUIE_MS) return false;
    Meteo m;
    copierMeteo(m);
    if (!pluieAttendue(m, minutesPluie, intensitePluie)) return false;
    derniereAlertePluie = millis();
    alertePluieDejaMontree = true;
  } else {
    minutesPluie = 20;
    intensitePluie = 0.8f;
  }
  arreterImage();
  typeAffiche = ECRAN_PLUIE;
  dureePage = DUREE_ALERTE_PLUIE_MS;
  debutPage = millis();
  dernierDessinInterruption = millis();
  dessinerAlertePluie(minutesPluie, intensitePluie, millis());
  return true;
}

int positionMessage() {  // x de la première lettre, selon le temps écoulé
  return LARGEUR - (int)((millis() - debutPage) * VITESSES_PX_S[vitesseMessage] / 1000);
}

// --- Messages (v1.17) : horaires et infos du moment ---------------------------

// Le message est-il d'actualité ? Jours de la semaine, plage horaire (qui peut
// passer minuit : 22:00 → 02:00), période (qui peut passer le 31 décembre si
// elle revient chaque année). Heure inconnue : seuls les messages sans
// condition passent.
bool messageActif(const MessageDefilant &m) {
  if (!m.texte[0]) return false;
  struct tm t;
  if (!heureLocale(t)) return m.jours == 0x7F && m.deMinute < 0 && !m.periode;
  if (!((m.jours >> ((t.tm_wday + 6) % 7)) & 1)) return false;  // bit 0 = lundi
  if (m.deMinute >= 0) {
    int maintenant = t.tm_hour * 60 + t.tm_min;
    bool dedans = m.deMinute < m.aMinute ? (maintenant >= m.deMinute && maintenant < m.aMinute)
                                         : (maintenant >= m.deMinute || maintenant < m.aMinute);
    if (!dedans) return false;
  }
  if (m.periode) {
    int mois = t.tm_mon + 1, jour = t.tm_mday;
    if (m.annuel) {
      int auj = mois * 100 + jour, du = m.mDu * 100 + m.jDu, au = m.mAu * 100 + m.jAu;
      if (du <= au ? (auj < du || auj > au) : (auj < du && auj > au)) return false;
    } else {
      long auj = (t.tm_year + 1900) * 10000L + mois * 100 + jour;
      if (auj < m.aDu * 10000L + m.mDu * 100 + m.jDu || auj > m.aAu * 10000L + m.mAu * 100 + m.jAu) return false;
    }
  }
  return true;
}

// Première lettre en minuscule (« Pluie » → « pluie », « Éclaircies » → « éclaircies »).
void minusculeInitiale(char *s) {
  if (s[0] >= 'A' && s[0] <= 'Z') s[0] += 32;
  else if ((uint8_t)s[0] == 0xC3 && (uint8_t)s[1] >= 0x80 && (uint8_t)s[1] <= 0x9E) s[1] += 0x20;
}

// Valeur d'une info entre accolades : {heure} {date} {jour} {temp} {meteo}
// {fete} (ou {time} {day} {weather} {nameday}), ou le nom d'un compte à
// rebours (jours restants). false : mot inconnu, laissé tel quel.
bool valeurInfo(const char *mot, size_t n, char *sortie, size_t taille) {
  auto est = [&](const char *a) { return strlen(a) == n && !strncasecmp(mot, a, n); };
  struct tm t;
  bool heure = heureLocale(t);
  if (est("heure") || est("time")) {
    if (!heure) strlcpy(sortie, "--:--", taille);
    else if (reglages.format12h) snprintf(sortie, taille, "%d:%02d %s", heureAffichee(t.tm_hour), t.tm_min, t.tm_hour < 12 ? "AM" : "PM");
    else snprintf(sortie, taille, langue ? "%02d:%02d" : "%dh%02d", t.tm_hour, t.tm_min);
    return true;
  }
  if (est("jour") || est("day")) {
    strlcpy(sortie, heure ? (langue ? JOURS_LONGS_EN : JOURS_LONGS)[t.tm_wday] : "?", taille);
    if (!langue) minusculeInitiale(sortie);
    return true;
  }
  if (est("date")) {
    if (!heure) strlcpy(sortie, "?", taille);
    else if (langue) snprintf(sortie, taille, "%s %d %s", JOURS_LONGS_EN[t.tm_wday], t.tm_mday, MOIS_LONGS_EN[t.tm_mon]);
    else { snprintf(sortie, taille, "%s %d %s", JOURS_LONGS[t.tm_wday], t.tm_mday, MOIS_LONGS[t.tm_mon]); minusculeInitiale(sortie); }
    return true;
  }
  if (est("temp") || est("meteo") || est("météo") || est("weather")) {
    Meteo m;
    if (!copierMeteo(m)) { strlcpy(sortie, "?", taille); return true; }
    if (est("temp")) snprintf(sortie, taille, "%d°", (int)roundf(m.temperature));
    else { strlcpy(sortie, decrireMeteo(m.code).libelle, taille); minusculeInitiale(sortie); }
    return true;
  }
  if (est("fete") || est("fête") || est("nameday")) {
    const char *f = heure ? feteDuJour(t.tm_mon + 1, t.tm_mday) : "?";
    strlcpy(sortie, f[0] == '*' ? f + 1 : f, taille);  // « * » = fête ou jour férié
    return true;
  }
  for (int i = 0; i < reglages.nbComptes; i++) {  // nom d'un compte à rebours : jours restants
    if (!est(reglages.comptes[i].nom)) continue;
    long reste = 0;
    SituationCompte s = situationCompte(reglages.comptes[i], reste);
    if (s == COMPTE_SANS_HEURE) strlcpy(sortie, "?", taille);
    else snprintf(sortie, taille, "%ld", s == COMPTE_A_VENIR ? reste / 86400 : 0L);
    return true;
  }
  return false;
}

void developperMessage(const char *source, char *dest, size_t taille) {
  size_t o = 0;
  for (const char *p = source; *p && o + 1 < taille;) {
    const char *fin = *p == '{' ? strchr(p + 1, '}') : nullptr;
    char valeur[64];
    if (fin && fin - p - 1 <= 40 && valeurInfo(p + 1, fin - p - 1, valeur, sizeof valeur)) {
      size_t l = strlen(valeur);
      if (o + l >= taille) break;
      memcpy(dest + o, valeur, l);
      o += l;
      p = fin + 1;
    } else {
      dest[o++] = *p++;
    }
  }
  dest[o] = 0;
}

// Démarre le message n° i : un passage complet, de droite à gauche.
void commencerMessage(int i) {
  const MessageDefilant &m = reglages.messages[i];
  developperMessage(m.texte, messageAffiche, sizeof messageAffiche);
  couleurMessage = m.couleur;
  vitesseMessage = m.vitesse;
  int distance = LARGEUR + largeurTexte(messageAffiche, 2);
  dureePage = (uint32_t)distance * 1000UL / VITESSES_PX_S[vitesseMessage] + 200;
  dernierXMessage = LARGEUR;
  dessinerMessage(messageAffiche, LARGEUR, couleurMessage, millis());
}

// v1.23 : écran Images sauté pour une mise à jour (images.h, ouvrirImage) →
// rattrapé en fin de tour, avant de recommencer l'ordre (ecranSuivant).
bool imagesEnRetard = false;    // sauté, pas encore rattrapé
bool rattrapageImages = false;  // l'écran Images affiché est le rattrapage (hors ordre)

// Démarre la page « sousPage » de l'écran courant ; false s'il n'y en a pas.
bool demarrerPage() {
  if (positionOrdre >= reglages.nbOrdre) positionOrdre = 0;
  int type = rattrapageImages ? ECRAN_IMAGES : reglages.ordre[positionOrdre];
  // L'écran Images, la Bourse II et les comptes à rebours (v1.14) gardent leur
  // image ouverte d'une page à l'autre (le GIF de fond continue sans recommencer).
  if (type != ECRAN_IMAGES && type != ECRAN_BOURSE2 && type != ECRAN_COMPTE) arreterImage();

  switch (type) {
    case ECRAN_HORLOGE:
      if (sousPage > 0) return false;
      dureePage = reglages.dureeHorloge * 1000UL;
      derniereSeconde = -1;
      styleHorloge = reglages.horlogeStyle == STYLE_ALTERNER ? prochainStyle++ % NB_STYLES_ALTERNES : reglages.horlogeStyle;
      copieMeteoHorloge = 0;  // horloge météo : données fraîches dès la première image
      commencerBlocs();      // les horloges animées se construisent à l'arrivée
      commencerMorphing();
      dessinerHorlogeSelonStyle();
      break;

    case ECRAN_METEO: {
      if (sousPage > 2 || !copierMeteo(meteoAffichee)) return false;
      dureePage = reglages.dureePageMeteo * 1000UL;
      dernierDessinMeteo = millis();
      dessinerMeteo(meteoAffichee, sousPage, millis() / PERIODE_ANIMATION_MS);
      break;
    }

    case ECRAN_BOURSE:
    case ECRAN_BOURSE2: {  // une page par action ; Bourse II (v1.9) : sur l'image de fond
      // v1.23 : page suivante du même écran → l'action affichée sera poussée (glissement)
      bool suite = typeAffiche == type;
      if (suite) actifPrecedent = actifAffiche;
      while (sousPage < reglages.nbActions && !copierActif(sousPage, actifAffiche)) sousPage++;
      if (sousPage >= reglages.nbActions) {
        if (type == ECRAN_BOURSE2) arreterImage();
        return false;
      }
      avecPrecedent = suite;
      if (type == ECRAN_BOURSE2) preparerFond(reglages.fondBourse, true);  // fond fixe (v1.23), sinon noir
      dureePage = reglages.dureePageBourse * 1000UL;
      typeAffiche = type;  // (pour dessinerBourseAffichee ; aussi fait plus bas)
      dernierDessinBourse = millis();
      dernierePhaseFleche = 0;
      dessinerBourseAffichee(0);
      break;
    }

    case ECRAN_IMAGES: {
      if (sousPage >= reglages.imagesParPassage || nbImages == 0) { arreterImage(); return false; }
      bool ouverte = false;
      for (int essai = 0; essai < nbImages && !ouverte; essai++) {
        uint32_t refusees = nbEchecsMemoireImage;
        ouverte = ouvrirImage(images[prochaineImage % nbImages]);
        if (!ouverte && (nbEchecsMemoireImage != refusees || imageRepoussee)) break;  // v1.18 : mémoire manquante, inutile d'essayer les autres ; v1.23 : mise à jour en cours, écran sauté
        prochaineImage++;
      }
      if (!ouverte) {
        if (imageRepoussee) {
          arreterImage();
          if (sousPage == 0) imagesEnRetard = true;  // rien montré : à rattraper en fin de tour
        }
        return false;
      }
      if (sousPage == 0) imagesEnRetard = false;
      dureePage = reglages.dureeImage * 1000UL;
      break;
    }

    case ECRAN_MESSAGE: {  // v1.17 : une page par message d'actualité
      while (sousPage < reglages.nbMessages && !messageActif(reglages.messages[sousPage])) sousPage++;
      if (sousPage >= reglages.nbMessages) return false;
      commencerMessage(sousPage);
      break;
    }

    case ECRAN_COMPTE: {  // une page par compte à rebours en cours
      long reste = 0;
      SituationCompte s = COMPTE_TERMINE;
      while (sousPage < reglages.nbComptes &&
             (s = situationCompte(reglages.comptes[sousPage], reste)) >= COMPTE_TERMINE) sousPage++;
      if (sousPage >= reglages.nbComptes) { arreterImage(); return false; }
      fondCompte = preparerFond(reglages.comptes[sousPage].fond);  // v1.14
      dureePage = reglages.dureeCompte * 1000UL;
      dernierDessinCompte = millis();
      dessinerCompte(reglages.comptes[sousPage], s, reste, millis(), fondCompte ? fondImage : nullptr);
      break;
    }

    case ECRAN_EPHEMERIDE: {  // 2 pages : fête du jour, soleil et lune
      if (sousPage > 1 || time(nullptr) < 1700000000) return false;
      dureePage = reglages.dureeEphemeride * 1000UL;
      dernierDessinEphemeride = millis();
      dessinerEphemeride(sousPage, millis());
      break;
    }

    default:
      return false;
  }
  typeAffiche = type;
  debutPage = millis();
  return true;
}

// Passe à l'écran suivant de l'ordre, en sautant ceux sans contenu. Une
// notification en attente ou une alerte pluie passe avant.
void ecranSuivant() {
  if (commencerNotification() || commencerAlertePluie()) return;
  if (rattrapageImages) rattrapageImages = false;  // rattrapage fini : l'ordre reprend au début
  else if (imagesEnRetard && positionOrdre == reglages.nbOrdre - 1 && !connexionsEnCours) {
    rattrapageImages = true;  // fin de tour : l'écran Images sauté plus tôt
    sousPage = 0;
    if (demarrerPage()) return;
    rattrapageImages = false;
  }
  for (int i = 0; i < reglages.nbOrdre; i++) {
    positionOrdre = (positionOrdre + 1) % reglages.nbOrdre;
    if (positionOrdre == 0) cyclesTermines++;
    sousPage = 0;
    if (demarrerPage()) return;
  }
  arreterImage();  // rien n'est disponible : horloge de secours
  typeAffiche = ECRAN_HORLOGE;
  styleHorloge = STYLE_CLASSIQUE;
  dureePage = 5000;
  debutPage = millis();
  derniereSeconde = -1;
  dessinerHorloge();
}

void pageSuivante() {
  sousPage++;
  if (!demarrerPage()) ecranSuivant();
}

void commencerSequence() {
  positionOrdre = 0;
  sousPage = 0;
  rattrapageImages = imagesEnRetard = false;
  if (commencerNotification()) return;
  if (!demarrerPage()) ecranSuivant();
}

// Bouton de l'appareil : une notification en cours est retirée (lue).
void passerEcranSuivant() {
  if (typeAffiche == ECRAN_NOTIFICATION) retirerNotification();
  ecranSuivant();
}

// Notification reçue par la page web : affichée tout de suite, sauf si une
// autre est déjà à l'écran (elle attend son tour).
void notificationRecue() {
  if (typeAffiche != ECRAN_NOTIFICATION) commencerNotification();
}

// Bouton « Montrer sur l'écran » de la page web (v1.6) : saute à la première
// étape de ce type dans l'ordre des écrans. false s'il n'y en a pas.
bool afficherEcran(int type) {
  rattrapageImages = false;  // v1.23 : demande de la page, hors rattrapage
  for (int i = 0; i < reglages.nbOrdre; i++) {
    if (reglages.ordre[i] != type) continue;
    positionOrdre = i;
    sousPage = 0;
    if (demarrerPage()) return true;
    ecranSuivant();  // pas de contenu pour l'instant (ex. météo pas encore reçue)
    return false;
  }
  return false;
}

// Bouton « Afficher » d'une image (v1.6) : l'image tout de suite, pendant la
// durée d'une image, puis l'ordre des écrans reprend où il en était.
bool afficherImageMaintenant(const String &chemin) {
  rattrapageImages = false;  // v1.23 : demande de la page, hors rattrapage
  if (!ouvrirImage(chemin, false, false, true)) { ecranSuivant(); return false; }  // demandée : même pendant une mise à jour
  typeAffiche = ECRAN_IMAGES;
  sousPage = 1000;  // la page suivante n'existera pas : retour à l'ordre normal
  dureePage = (reglages.dureeImage < 10 ? 10 : reglages.dureeImage) * 1000UL;
  debutPage = millis();
  return true;
}

// v1.18 : pendant une mise à jour (connexions sécurisées), la page suivante ne
// doit pas ouvrir d'image (pas assez de mémoire pour les deux, voir commun.h) :
// l'écran en cours reste affiché jusqu'à la fin de la mise à jour, 20 s au plus.
bool dernierePage() {
  switch (typeAffiche) {
    case ECRAN_METEO: return sousPage >= 2;
    case ECRAN_BOURSE: case ECRAN_BOURSE2: return sousPage + 1 >= reglages.nbActions;
    case ECRAN_IMAGES: return sousPage + 1 >= reglages.imagesParPassage;
    case ECRAN_COMPTE: return sousPage + 1 >= reglages.nbComptes;
    case ECRAN_MESSAGE: return sousPage + 1 >= reglages.nbMessages;
    case ECRAN_EPHEMERIDE: return sousPage >= 1;
    default: return true;
  }
}

bool suiteOuvreImage() {
  if (!dernierePage()) return typeAffiche == ECRAN_IMAGES;  // chaque page de l'écran Images ouvre une image
  if (reglages.nbOrdre == 0) return false;
  // v1.23 : fin de tour avec un écran Images à rattraper (ecranSuivant)
  if (imagesEnRetard && !rattrapageImages && positionOrdre == reglages.nbOrdre - 1 && nbImages > 0) return true;
  int suivant = reglages.ordre[(positionOrdre + 1) % reglages.nbOrdre];
  if (suivant == ECRAN_IMAGES) return nbImages > 0;
  if (suivant == ECRAN_BOURSE2) return reglages.fondBourse[0] != 0;
  if (suivant == ECRAN_COMPTE)
    for (int i = 0; i < reglages.nbComptes; i++) if (reglages.comptes[i].fond[0]) return true;
  return false;
}

uint32_t attenteDepuis = 0;
bool attendreConnexions() {
  // (un message qui a fini de défiler laisserait un écran vide : pas d'attente)
  if (!connexionsEnCours || decodeurOccupe || typeAffiche == ECRAN_MESSAGE || !suiteOuvreImage()) {
    attenteDepuis = 0;
    return false;
  }
  if (!attenteDepuis) attenteDepuis = millis() | 1;
  if (millis() - attenteDepuis > 20000) { attenteDepuis = 0; return false; }
  return true;
}

// Bouton « Montrer » d'un message de la page (v1.17) : ce message tout de
// suite, même hors de ses horaires, puis l'ordre des écrans reprend.
bool afficherMessageNumero(int i) {
  rattrapageImages = false;  // v1.23 : demande de la page, hors rattrapage
  if (i < 0 || i >= reglages.nbMessages) return false;
  arreterImage();
  commencerMessage(i);
  typeAffiche = ECRAN_MESSAGE;
  sousPage = 1000;  // la page suivante n'existera pas : retour à l'ordre normal
  debutPage = millis();
  return true;
}

void gererSequence() {
  if (modeSecours) {  // v1.12 : rien d'autre tant que le WiFi n'est pas choisi
    if (!installationAffichee) arreterImage();
    dessinerInstallation();
    return;
  }
  if (installationAffichee) {  // WiFi revenu : l'ordre des écrans reprend
    installationAffichee = false;
    pageInstallation = -1;
    commencerSequence();
    return;
  }
  // v1.23 : une mise à jour attend le décodeur (commun.h) → le GIF de fond d'un
  // compte à rebours se fige sur son image en cours ; il repart (du début) 3 s
  // après la fin des connexions (la météo et les cours se suivent parfois : pas
  // de va-et-vient). Bourse II : fond fixe, ouvert là s'il a fallu l'attendre.
  if (typeAffiche == ECRAN_BOURSE2 || typeAffiche == ECRAN_COMPTE) {
    if (connexionDemandee || connexionsEnCours) figerFondGif();
    else if (fondFige && !connexionsEnCours && millis() - finConnexionsMillis > 3000) {
      String chemin = imageAffichee;  // (ouvrirImage efface imageAffichee)
      bool bourse = typeAffiche == ECRAN_BOURSE2;
      // mémoire insuffisante : fond noir, nouvel essai à la page suivante
      if (ouvrirImage(chemin, true, bourse) && bourse) dessinerBourseAffichee(millis() - debutPage);
    }
  }
  if (typeAffiche == ECRAN_IMAGES) {
    if (connexionDemandee && millis() - demandeMillis > ATTENTE_MAX_IMAGE_MS) figerImage();
    else if (imageFigee && !connexionsEnCours && !connexionDemandee && millis() - finConnexionsMillis > 3000) {
      String chemin = imageAffichee;  // (ouvrirImage efface imageAffichee)
      if (!ouvrirImage(chemin) && imageRepoussee) imageFigee = true;  // connexion commencée entre-temps : plus tard
    }
    avancerImage();
  } else if (typeAffiche == ECRAN_BOURSE || typeAffiche == ECRAN_BOURSE2) {
    animerBourse();  // v1.23
  } else if (typeAffiche == ECRAN_METEO) {
    // pages 0 (maintenant) et 2 (prévisions) : icônes animées
    if (sousPage != 1 && millis() - dernierDessinMeteo >= PERIODE_ANIMATION_MS) {
      dernierDessinMeteo = millis();
      dessinerMeteo(meteoAffichee, sousPage, millis() / PERIODE_ANIMATION_MS);
    }
  } else if (typeAffiche == ECRAN_MESSAGE) {
    int x = positionMessage();
    if (x != dernierXMessage) {
      dernierXMessage = x;
      dessinerMessage(messageAffiche, x, couleurMessage, millis());
    }
  } else if (typeAffiche == ECRAN_COMPTE) {
    if (millis() - dernierDessinCompte >= PERIODE_COMPTE_MS) {
      dernierDessinCompte = millis();
      long reste = 0;
      SituationCompte s = sousPage < reglages.nbComptes ? situationCompte(reglages.comptes[sousPage], reste)
                                                         : COMPTE_TERMINE;
      if (s >= COMPTE_TERMINE) { pageSuivante(); return; }  // fini à minuit pile
      if (fondCompte) avancerGif();  // v1.14 : GIF de fond animé
      dessinerCompte(reglages.comptes[sousPage], s, reste, millis(), fondCompte ? fondImage : nullptr);
    }
  } else if (typeAffiche == ECRAN_EPHEMERIDE) {
    if (millis() - dernierDessinEphemeride >= 50) {
      dernierDessinEphemeride = millis();
      dessinerEphemeride(sousPage, millis());
    }
  } else if (typeAffiche == ECRAN_NOTIFICATION) {
    int x = positionNotification();
    if (x != dernierXMessage || millis() - dernierDessinInterruption >= 100) {  // cadre clignotant
      dernierXMessage = x;
      dernierDessinInterruption = millis();
      dessinerMessage(notifications[0].texte, x, notifications[0].couleur, millis(), true);
    }
  } else if (typeAffiche == ECRAN_PLUIE) {
    if (millis() - dernierDessinInterruption >= PERIODE_ANIMATION_MS) {
      dernierDessinInterruption = millis();
      dessinerAlertePluie(minutesPluie, intensitePluie, millis());
    }
  } else if (typeAffiche == ECRAN_HORLOGE && styleHorloge != STYLE_CLASSIQUE) {
    if (millis() - dernierDessinHorloge >= PERIODE_HORLOGE_ANIMEE_MS) dessinerHorlogeSelonStyle();
  } else if (typeAffiche == ECRAN_HORLOGE) {
    struct tm t;
    if (heureLocale(t) && t.tm_sec != derniereSeconde) {
      derniereSeconde = t.tm_sec;
      dessinerHorloge();
    }
  }
  if (millis() - debutPage >= dureePage) {
    if (typeAffiche == ECRAN_NOTIFICATION) { retirerNotification(); ecranSuivant(); }
    else if (typeAffiche == ECRAN_PLUIE) ecranSuivant();
    else if (!attendreConnexions()) pageSuivante();  // v1.18 : sinon l'écran en cours reste un peu
  }
}
