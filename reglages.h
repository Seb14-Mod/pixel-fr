// Réglages modifiables depuis la page web /reglages, enregistrés dans la
// mémoire NVS de l'ESP32 (zone séparée : les images ne sont jamais touchées).
// Valeurs par défaut : config.h (premier démarrage, bouton « valeurs par défaut »).
//
// Accès : le serveur web et l'affichage tournent sur le cœur 1 (sans verrou
// entre eux) ; la tâche réseau (cœur 0) lit la ville et les actions sous
// « verrou ». Toute modification passe par appliquerReglages().
#pragma once
#include <Preferences.h>
#include <ArduinoJson.h>
#include <memory>  // v1.14 : unique_ptr (copies de travail des réglages sur le tas)
#include <new>

static const int MAX_ORDRE = 8;
static const char *const NOMS_ECRANS[] = {"horloge", "meteo", "bourse", "images", "message", "compte", "ephemeride", "bourse2"};
static const int NB_TYPES_ECRAN = 8;

// Message défilant et comptes à rebours (v1.4)
static const int MAX_CARACTERES_MESSAGE = 120;
static const int MAX_CARACTERES_NOM = 20;
// v1.14 : 8 comptes (3 avant). Plus, les réglages enregistrés (un seul texte
// en mémoire NVS, 4 000 octets au plus) dépasseraient la limite si tout est
// rempli au maximum : 8 comptes complets ≈ 3,3 Ko en tout.
static const int MAX_COMPTES = 8;
static const char *const NOMS_COULEURS[] = {"blanc", "jaune", "cyan", "vert", "orange", "rouge", "arc-en-ciel"};
static const int NB_COULEURS = 7;
static const int COULEUR_ARC_EN_CIEL = 6;
static const char *const NOMS_VITESSES[] = {"lente", "normale", "rapide"};
static const int VITESSES_PX_S[] = {25, 40, 60};
static const int NB_VITESSES = 3;
// Style de l'horloge (v1.5), même ordre que StyleHorloge (horloges.h).
static const char *const NOMS_STYLES_HORLOGE[] = {"classique", "blocs", "morphing", "meteo", "alterner"};
static const int NB_STYLES_HORLOGE = 5;
// Unités de la météo (v1.6) : valeurs envoyées à Open-Meteo.
static const char *const NOMS_UNITES_TEMPERATURE[] = {"C", "F"};
static const char *const NOMS_UNITES_VENT[] = {"km/h", "m/s", "mph"};
static const char *const NOMS_UNITES_PRESSION[] = {"hPa", "mmHg", "inHg", "kPa", "masquee"};
static const int PRESSION_MASQUEE = 4;
// Période de la courbe de bourse (v1.8) : plage et intervalle Yahoo, étiquette
// (v1.10 : étiquette anglaise, 5D / 1M / 6M / 1Y).
struct PeriodeBourse { const char *nom, *plage, *intervalle, *courtFr, *long_, *courtEn; };
static const PeriodeBourse PERIODES_BOURSE[] = {
  {"jour", "1d", "15m", "", "", ""},             {"5jours", "5d", "60m", "5J", "5 jours", "5D"},
  {"mois", "1mo", "1d", "1M", "1 mois", "1M"},   {"6mois", "6mo", "1d", "6M", "6 mois", "6M"},
  {"an", "1y", "1wk", "1A", "1 an", "1Y"}};
inline const char *etiquettePeriode(int i) { return T(PERIODES_BOURSE[i].courtFr, PERIODES_BOURSE[i].courtEn); }
static const char *const NOMS_LANGUES[] = {"fr", "en"};  // v1.10

// Devise d'affichage des cours (v1.11), indépendante de la langue : les cours
// cotés dans une autre devise sont convertis au taux Yahoo « XXXYYY=X ».
// devant : en anglais, symbole devant le nombre (« $85.26 ») ; sinon après.
struct Devise { const char *code, *symbole; bool devant; };
static const Devise DEVISES[] = {
  {"EUR", "€", true}, {"USD", "$", true}, {"GBP", "£", true}, {"CHF", "CHF", false},
  {"CAD", "C$", true}, {"AUD", "A$", true}, {"JPY", "¥", true}};
static const int NB_DEVISES = sizeof(DEVISES) / sizeof(DEVISES[0]);
static const char *const NOMS_DEVISES[] = {"EUR", "USD", "GBP", "CHF", "CAD", "AUD", "JPY"};
static const int NB_PERIODES_BOURSE = 5;
static const char *const NOMS_PERIODES_BOURSE[] = {"jour", "5jours", "mois", "6mois", "an"};
// Animations des cours (v1.23), combinables : un bit chacune, dans cet ordre.
static const char *const NOMS_ANIMATIONS_BOURSE[] = {"glissement", "compteur", "fleche", "lignes", "courbe", "eclat"};
static const int NB_ANIMATIONS_BOURSE = 6;
// v1.23 : vitesse des animations, durées multipliées par LENTEURS_ANIMATIONS / 100
static const char *const NOMS_VITESSES_ANIMATIONS[] = {"tres_lente", "lente", "normale", "rapide"};
static const int LENTEURS_ANIMATIONS[] = {300, 220, 150, 100};
static const int NB_VITESSES_ANIMATIONS = 4;
enum { ANIM_GLISSEMENT = 1, ANIM_COMPTEUR = 2, ANIM_FLECHE = 4, ANIM_LIGNES = 8, ANIM_COURBE = 16, ANIM_ECLAT = 32 };

// Fuseaux horaires proposés (v1.8) : nom IANA (envoyé à Open-Meteo), règle
// POSIX (heure d'été comprise) pour l'horloge de l'ESP32, libellé de la page,
// groupe du menu (v1.9). v1.9 : tous les décalages de la page GeekMagic
// (UTC−12 à UTC+14, demi-heures et quarts d'heure compris), avec de vrais
// fuseaux : l'heure d'été suit les règles de chaque pays. Noms vérifiés
// auprès d'Open-Meteo le 23/11/2026.
struct Fuseau { const char *nom, *posix, *libelle, *groupe; };
static const Fuseau FUSEAUX[] = {
  {"Europe/Paris", "CET-1CEST,M3.5.0,M10.5.0/3", "France, Belgique, Suisse, Europe centrale", "Europe"},
  {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0", "Royaume-Uni, Irlande", "Europe"},
  {"Europe/Lisbon", "WET0WEST,M3.5.0/1,M10.5.0", "Portugal", "Europe"},
  {"Atlantic/Azores", "<-01>1<+00>,M3.5.0/0,M10.5.0/1", "Açores (UTC−1)", "Europe"},
  {"Europe/Athens", "EET-2EEST,M3.5.0/3,M10.5.0/4", "Grèce, Finlande, Roumanie", "Europe"},
  {"Europe/Istanbul", "<+03>-3", "Turquie", "Europe"},
  {"Europe/Moscow", "MSK-3", "Moscou", "Europe"},
  {"Indian/Reunion", "<+04>-4", "La Réunion, Maurice", "Outre-mer"},
  {"Indian/Mayotte", "EAT-3", "Mayotte", "Outre-mer"},
  {"America/Martinique", "AST4", "Martinique, Guadeloupe", "Outre-mer"},
  {"America/Cayenne", "<-03>3", "Guyane", "Outre-mer"},
  {"America/Miquelon", "<-03>3<-02>,M3.2.0,M11.1.0", "Saint-Pierre-et-Miquelon", "Outre-mer"},
  {"Pacific/Tahiti", "<-10>10", "Polynésie française (Tahiti)", "Outre-mer"},
  {"Pacific/Marquesas", "<-0930>9:30", "Îles Marquises (UTC−9:30)", "Outre-mer"},
  {"Pacific/Noumea", "<+11>-11", "Nouvelle-Calédonie, Vanuatu", "Outre-mer"},
  {"Pacific/Wallis", "<+12>-12", "Wallis-et-Futuna", "Outre-mer"},
  {"Africa/Abidjan", "GMT0", "Afrique de l'Ouest (Dakar, Abidjan)", "Afrique"},
  {"Atlantic/Cape_Verde", "<-01>1", "Cap-Vert (UTC−1)", "Afrique"},
  {"Africa/Algiers", "CET-1", "Algérie, Tunisie", "Afrique"},
  {"Africa/Lagos", "WAT-1", "Afrique centrale (Kinshasa, Douala)", "Afrique"},
  {"Africa/Johannesburg", "SAST-2", "Afrique du Sud", "Afrique"},
  {"Africa/Nairobi", "EAT-3", "Afrique de l'Est (Nairobi)", "Afrique"},
  {"America/St_Johns", "NST3:30NDT,M3.2.0,M11.1.0", "Terre-Neuve (UTC−3:30)", "Amériques"},
  {"America/Halifax", "AST4ADT,M3.2.0,M11.1.0", "Atlantique (Halifax)", "Amériques"},
  {"America/Toronto", "EST5EDT,M3.2.0,M11.1.0", "Québec, Ontario, New York", "Amériques"},
  {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0", "Chicago", "Amériques"},
  {"America/Mexico_City", "CST6", "Mexique", "Amériques"},
  {"America/Denver", "MST7MDT,M3.2.0,M11.1.0", "Denver", "Amériques"},
  {"America/Phoenix", "MST7", "Arizona", "Amériques"},
  {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0", "Los Angeles, Vancouver", "Amériques"},
  {"America/Anchorage", "AKST9AKDT,M3.2.0,M11.1.0", "Alaska", "Amériques"},
  {"Pacific/Honolulu", "HST10", "Hawaï", "Amériques"},
  {"America/Bogota", "<-05>5", "Colombie, Pérou", "Amériques"},
  {"America/Sao_Paulo", "<-03>3", "Brésil (São Paulo)", "Amériques"},
  {"America/Argentina/Buenos_Aires", "<-03>3", "Argentine", "Amériques"},
  {"Atlantic/South_Georgia", "<-02>2", "Géorgie du Sud (UTC−2)", "Amériques"},
  {"Asia/Dubai", "<+04>-4", "Dubaï", "Asie"},
  {"Asia/Tehran", "<+0330>-3:30", "Iran (UTC+3:30)", "Asie"},
  {"Asia/Kabul", "<+0430>-4:30", "Afghanistan (UTC+4:30)", "Asie"},
  {"Asia/Karachi", "PKT-5", "Pakistan", "Asie"},
  {"Asia/Kolkata", "IST-5:30", "Inde (UTC+5:30)", "Asie"},
  {"Asia/Kathmandu", "<+0545>-5:45", "Népal (UTC+5:45)", "Asie"},
  {"Asia/Dhaka", "<+06>-6", "Bangladesh", "Asie"},
  {"Asia/Yangon", "<+0630>-6:30", "Birmanie (UTC+6:30)", "Asie"},
  {"Asia/Bangkok", "<+07>-7", "Thaïlande, Viêt Nam", "Asie"},
  {"Asia/Shanghai", "CST-8", "Chine, Singapour", "Asie"},
  {"Asia/Tokyo", "JST-9", "Japon, Corée du Sud", "Asie"},
  {"Australia/Perth", "AWST-8", "Australie de l'Ouest (Perth)", "Océanie"},
  {"Australia/Eucla", "<+0845>-8:45", "Eucla (UTC+8:45)", "Océanie"},
  {"Australia/Darwin", "ACST-9:30", "Darwin (UTC+9:30)", "Océanie"},
  {"Australia/Adelaide", "ACST-9:30ACDT,M10.1.0,M4.1.0/3", "Adélaïde (UTC+9:30)", "Océanie"},
  {"Australia/Brisbane", "AEST-10", "Brisbane", "Océanie"},
  {"Australia/Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3", "Sydney", "Océanie"},
  {"Pacific/Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3", "Nouvelle-Zélande", "Océanie"},
  {"Pacific/Chatham", "<+1245>-12:45<+1345>,M9.5.0/2:45,M4.1.0/3:45", "Îles Chatham (UTC+12:45)", "Océanie"},
  {"Pacific/Tongatapu", "<+13>-13", "Tonga (UTC+13)", "Océanie"},
  {"Pacific/Kiritimati", "<+14>-14", "Kiribati, îles de la Ligne (UTC+14)", "Océanie"},
  {"Pacific/Pago_Pago", "SST11", "Samoa américaines (UTC−11)", "Océanie"},
  {"Etc/GMT+12", "<-12>12", "UTC−12 (ligne de changement de date)", "Autres"},
  {"UTC", "UTC0", "UTC (temps universel)", "Autres"}};
static const int NB_FUSEAUX = sizeof(FUSEAUX) / sizeof(FUSEAUX[0]);

const Fuseau &fuseauNomme(const char *nom) {
  for (int i = 0; i < NB_FUSEAUX; i++) if (strcmp(nom, FUSEAUX[i].nom) == 0) return FUSEAUX[i];
  return FUSEAUX[0];
}

struct CompteRebours {
  char nom[MAX_CARACTERES_NOM * 3 + 1];  // UTF-8
  int annee, mois, jour, heure, minute;
  bool annuel;                           // repart chaque année (anniversaire, Noël…)
  // v1.14 : couleurs (indices dans NOMS_COULEURS), vitesse des effets (arc-en-ciel,
  // étincelles du jour J, défilement d'un nom long) et image de fond (vide = noir)
  int couleurNom, couleur, vitesse;
  char fond[44];
};
static const int COULEUR_NOM_COMPTE = 1;      // jaune (comme avant la v1.14)
static const int COULEUR_DECOMPTE = 2;        // cyan

// Messages défilants (v1.17 : plusieurs, avec horaires). Rangés dans la
// mémoire NVS sous leur propre clé « messages » : avec eux, le bloc de
// réglages dépasserait la limite de 4 000 octets d'un texte NVS.
static const int MAX_MESSAGES = 6;
struct MessageDefilant {
  char texte[MAX_CARACTERES_MESSAGE * 3 + 1];  // UTF-8 ; {heure}, {temp}… remplacés à l'affichage
  int couleur, vitesse;                        // indices dans NOMS_COULEURS, NOMS_VITESSES
  uint8_t jours;                               // bit 0 = lundi … bit 6 = dimanche (0x7F = tous les jours)
  int16_t deMinute, aMinute;                   // plage horaire (minutes depuis minuit), -1 = toute la journée
  bool periode;                                // affiché seulement du … au …
  int aDu, mDu, jDu, aAu, mAu, jAu;
  bool annuel;                                 // la période revient chaque année
};

struct Reglages {
  char villeNom[40];
  char latitude[12];
  char longitude[12];
  char actions[MAX_ACTIONS][16];
  int nbActions;
  int ordre[MAX_ORDRE];
  int nbOrdre;
  int dureeHorloge, dureePageMeteo, dureePageBourse, dureeImage, imagesParPassage;
  int lumJourPct, lumNuitPct, nuitDebut, nuitFin;
  int majMeteoMin;
  int majBourseS;        // v1.9 : en secondes (30 s au plus souvent) ; avant, en minutes
  bool graphiqueBourse;  // courbe de la journée sous chaque cours (v1.3)
  MessageDefilant messages[MAX_MESSAGES];  // v1.17 (un seul message de la v1.4 à la v1.16)
  int nbMessages;
  CompteRebours comptes[MAX_COMPTES];
  int nbComptes;
  int dureeCompte;
  int horlogeStyle;  // v1.5 : 0 classique, 1 blocs, 2 morphing, 3 alterner
  uint32_t couleurChiffres, couleurSecondes, couleurDate;  // v1.6, 0xRRGGBB
  bool blocsMulticolores;
  int vitesseBlocs;                    // 0 lente, 1 normale, 2 rapide
  int uniteTemperature, uniteVent;     // indices dans NOMS_UNITES_…
  bool alertePluie;                    // v1.7
  int dureeEphemeride;                 // v1.7, secondes par page
  // v1.8
  char fuseau[32];                     // nom IANA (liste FUSEAUX)
  char serveurNtp[64];
  bool format12h;
  bool afficherSecondes;               // v1.19 : secondes en chiffres (horloges classique, météo, blocs)
  uint32_t couleurMinutes, couleurDeuxPoints;
  int unitePression;                   // indice dans NOMS_UNITES_PRESSION
  int boursePeriode;                   // indice dans PERIODES_BOURSE
  bool modeNuit;
  // v1.9
  uint32_t couleurNomBourse, couleurPrixBourse;  // 0xRRGGBB
  char fondBourse[44];                 // image de fond de la Bourse II (nom dans /image), vide = noir
  int langue;                          // v1.10 : 0 français, 1 anglais (écran et page web)
  int devise;                          // v1.11 : indice dans DEVISES
  int animationsBourse;                // v1.23 : bits ANIM_…
  int vitesseAnimations;               // v1.23 : indice dans NOMS_VITESSES_ANIMATIONS
  int departCompteur;                  // v1.23 : % du cours d'où part le compteur (0 à 99)
};

// Nom d'image de fond acceptable (v1.9) : vide, ou un nom de fichier GIF/JPG
// sans dossier. L'image n'a pas besoin d'exister (elle peut être envoyée après).
bool nomFondValide(const char *n) {
  size_t l = strlen(n);
  if (l == 0) return true;
  if (l > 40 || n[0] == '.' || strchr(n, '/') || strchr(n, '\\')) return false;
  for (size_t i = 0; i < l; i++) if ((uint8_t)n[i] < 0x20 || n[i] == '"') return false;
  String s = n;
  s.toLowerCase();
  return s.endsWith(".gif") || s.endsWith(".jpg") || s.endsWith(".jpeg");
}

Reglages reglages;
volatile uint32_t versionReglages = 1;  // augmente à chaque changement

void reglagesParDefaut(Reglages &r) {
  memset(&r, 0, sizeof r);
  strlcpy(r.villeNom, VILLE_NOM, sizeof r.villeNom);
  strlcpy(r.latitude, VILLE_LATITUDE, sizeof r.latitude);
  strlcpy(r.longitude, VILLE_LONGITUDE, sizeof r.longitude);
  int n = sizeof(ACTIONS) / sizeof(ACTIONS[0]);
  r.nbActions = n < MAX_ACTIONS ? n : MAX_ACTIONS;
  for (int i = 0; i < r.nbActions; i++) strlcpy(r.actions[i], ACTIONS[i], sizeof r.actions[i]);
  static const int ORDRE_DEFAUT[] = ORDRE_ECRANS;
  int o = sizeof(ORDRE_DEFAUT) / sizeof(ORDRE_DEFAUT[0]);
  r.nbOrdre = o < MAX_ORDRE ? o : MAX_ORDRE;
  for (int i = 0; i < r.nbOrdre; i++) r.ordre[i] = ORDRE_DEFAUT[i];
  r.dureeHorloge = DUREE_HORLOGE_S;
  r.dureePageMeteo = DUREE_PAGE_METEO_S;
  r.dureePageBourse = DUREE_PAGE_BOURSE_S;
  r.dureeImage = DUREE_IMAGE_S;
  r.imagesParPassage = IMAGES_PAR_PASSAGE;
  r.lumJourPct = LUMINOSITE_JOUR_PCT;
  r.lumNuitPct = LUMINOSITE_NUIT_PCT;
  r.nuitDebut = NUIT_DEBUT_H;
  r.nuitFin = NUIT_FIN_H;
  r.majMeteoMin = MAJ_METEO_MIN;
  r.majBourseS = MAJ_BOURSE_S;
  r.graphiqueBourse = GRAPHIQUE_BOURSE;
  r.dureeCompte = DUREE_COMPTE_S;  // aucun message et aucun compte (memset)
  r.horlogeStyle = HORLOGE_STYLE;
  r.couleurChiffres = COULEUR_CHIFFRES;
  r.couleurSecondes = COULEUR_SECONDES;
  r.couleurDate = COULEUR_DATE;
  r.blocsMulticolores = BLOCS_MULTICOLORES;
  r.vitesseBlocs = VITESSE_BLOCS;
  r.uniteTemperature = UNITE_TEMPERATURE;
  r.uniteVent = UNITE_VENT;
  r.alertePluie = ALERTE_PLUIE;
  r.dureeEphemeride = DUREE_EPHEMERIDE_S;
  strlcpy(r.fuseau, FUSEAU_HORAIRE, sizeof r.fuseau);
  strlcpy(r.serveurNtp, SERVEUR_NTP, sizeof r.serveurNtp);
  r.format12h = FORMAT_12H;
  r.couleurMinutes = COULEUR_MINUTES;
  r.couleurDeuxPoints = COULEUR_DEUX_POINTS;
  r.unitePression = UNITE_PRESSION;
  r.boursePeriode = BOURSE_PERIODE;
  r.modeNuit = MODE_NUIT;
  r.couleurNomBourse = COULEUR_NOM_BOURSE;
  r.couleurPrixBourse = COULEUR_PRIX_BOURSE;
  strlcpy(r.fondBourse, FOND_BOURSE, sizeof r.fondBourse);
  r.animationsBourse = ANIMATIONS_BOURSE;
  r.vitesseAnimations = VITESSE_ANIMATIONS;
  r.departCompteur = DEPART_COMPTEUR;
  r.langue = LANGUE;
  r.devise = DEVISE;
}

void couleurEnTexte(uint32_t c, char *sortie, size_t taille) {  // « #00C8FF »
  snprintf(sortie, taille, "#%06lX", (unsigned long)(c & 0xFFFFFF));
}

// --- JSON -------------------------------------------------------------------

void reglagesVersJson(const Reglages &r, JsonDocument &d) {
  d["ville"]["nom"] = r.villeNom;
  d["ville"]["lat"] = r.latitude;
  d["ville"]["lon"] = r.longitude;
  JsonArray a = d["actions"].to<JsonArray>();
  for (int i = 0; i < r.nbActions; i++) a.add(r.actions[i]);
  JsonArray o = d["ordre"].to<JsonArray>();
  for (int i = 0; i < r.nbOrdre; i++) o.add(NOMS_ECRANS[r.ordre[i]]);
  d["durees"]["horloge"] = r.dureeHorloge;
  d["durees"]["meteo"] = r.dureePageMeteo;
  d["durees"]["bourse"] = r.dureePageBourse;
  d["durees"]["image"] = r.dureeImage;
  d["durees"]["images_par_passage"] = r.imagesParPassage;
  d["luminosite"]["jour"] = r.lumJourPct;
  d["luminosite"]["nuit"] = r.lumNuitPct;
  d["luminosite"]["nuit_debut"] = r.nuitDebut;
  d["luminosite"]["nuit_fin"] = r.nuitFin;
  d["maj"]["meteo"] = r.majMeteoMin;
  // v1.9 : en secondes ; « bourse » (minutes, arrondi au-dessus) reste écrit
  // pour qu'un retour à une version précédente garde un réglage valable.
  d["maj"]["bourse_s"] = r.majBourseS;
  d["maj"]["bourse"] = (r.majBourseS + 59) / 60;
  d["bourse_graphique"] = r.graphiqueBourse;
  d["durees"]["compte"] = r.dureeCompte;
  d["horloge_style"] = NOMS_STYLES_HORLOGE[r.horlogeStyle];
  char coul[3][8];
  couleurEnTexte(r.couleurChiffres, coul[0], sizeof coul[0]);
  couleurEnTexte(r.couleurSecondes, coul[1], sizeof coul[1]);
  couleurEnTexte(r.couleurDate, coul[2], sizeof coul[2]);
  d["horloge"]["couleur_chiffres"] = coul[0];
  d["horloge"]["couleur_secondes"] = coul[1];
  d["horloge"]["couleur_date"] = coul[2];
  d["horloge"]["blocs_multicolores"] = r.blocsMulticolores;
  d["horloge"]["vitesse_blocs"] = NOMS_VITESSES[r.vitesseBlocs];
  d["meteo_unites"]["temperature"] = NOMS_UNITES_TEMPERATURE[r.uniteTemperature];
  d["meteo_unites"]["vent"] = NOMS_UNITES_VENT[r.uniteVent];
  d["alerte_pluie"] = r.alertePluie;
  d["durees"]["ephemeride"] = r.dureeEphemeride;
  char coul2[2][8];
  couleurEnTexte(r.couleurMinutes, coul2[0], sizeof coul2[0]);
  couleurEnTexte(r.couleurDeuxPoints, coul2[1], sizeof coul2[1]);
  d["horloge"]["couleur_minutes"] = coul2[0];
  d["horloge"]["couleur_deux_points"] = coul2[1];
  d["horloge"]["format_12h"] = r.format12h;
  d["horloge"]["secondes"] = r.afficherSecondes;  // v1.19
  d["heure"]["fuseau"] = (char *)r.fuseau;
  d["heure"]["serveur_ntp"] = (char *)r.serveurNtp;
  d["meteo_unites"]["pression"] = NOMS_UNITES_PRESSION[r.unitePression];
  d["bourse_periode"] = NOMS_PERIODES_BOURSE[r.boursePeriode];
  d["luminosite"]["mode_nuit"] = r.modeNuit;
  char coul3[2][8];
  couleurEnTexte(r.couleurNomBourse, coul3[0], sizeof coul3[0]);
  couleurEnTexte(r.couleurPrixBourse, coul3[1], sizeof coul3[1]);
  d["bourse"]["couleur_nom"] = coul3[0];
  d["bourse"]["couleur_prix"] = coul3[1];
  d["bourse"]["fond"] = (char *)r.fondBourse;
  JsonArray anim = d["bourse"]["animations"].to<JsonArray>();  // v1.23
  for (int i = 0; i < NB_ANIMATIONS_BOURSE; i++) if (r.animationsBourse & (1 << i)) anim.add(NOMS_ANIMATIONS_BOURSE[i]);
  d["bourse"]["vitesse_animations"] = NOMS_VITESSES_ANIMATIONS[r.vitesseAnimations];
  d["bourse"]["depart_compteur"] = r.departCompteur;
  d["langue"] = NOMS_LANGUES[r.langue];
  d["devise"] = NOMS_DEVISES[r.devise];
  // v1.17 : plusieurs messages. « message » (le premier) reste écrit pour qu'un
  // retour à une version ≤ 1.16 garde au moins celui-là.
  JsonArray ms = d["messages"].to<JsonArray>();
  for (int i = 0; i < r.nbMessages; i++) {
    const MessageDefilant &m = r.messages[i];
    JsonObject o = ms.add<JsonObject>();
    o["texte"] = m.texte;
    o["couleur"] = NOMS_COULEURS[m.couleur];
    o["vitesse"] = NOMS_VITESSES[m.vitesse];
    char jours[8];
    for (int k = 0; k < 7; k++) jours[k] = (m.jours >> k) & 1 ? '1' : '0';
    jours[7] = 0;
    o["jours"] = jours;  // « 1111100 » = du lundi au vendredi
    if (m.deMinute >= 0) {
      char de[6], a[6];
      snprintf(de, sizeof de, "%02d:%02d", m.deMinute / 60, m.deMinute % 60);
      snprintf(a, sizeof a, "%02d:%02d", m.aMinute / 60, m.aMinute % 60);
      o["de"] = de;
      o["a"] = a;
    }
    if (m.periode) {
      char du[12], au[12];
      snprintf(du, sizeof du, "%04d-%02d-%02d", m.aDu, m.mDu, m.jDu);
      snprintf(au, sizeof au, "%04d-%02d-%02d", m.aAu, m.mAu, m.jAu);
      o["du"] = du;
      o["au"] = au;
      o["annuel"] = m.annuel;
    }
  }
  d["message"]["texte"] = r.nbMessages ? r.messages[0].texte : "";
  d["message"]["couleur"] = NOMS_COULEURS[r.nbMessages ? r.messages[0].couleur : MESSAGE_COULEUR];
  d["message"]["vitesse"] = NOMS_VITESSES[r.nbMessages ? r.messages[0].vitesse : MESSAGE_VITESSE];
  JsonArray c = d["comptes"].to<JsonArray>();
  for (int i = 0; i < r.nbComptes; i++) {
    const CompteRebours &k = r.comptes[i];
    char date[12], heure[6];
    snprintf(date, sizeof date, "%04d-%02d-%02d", k.annee, k.mois, k.jour);
    snprintf(heure, sizeof heure, "%02d:%02d", k.heure, k.minute);
    JsonObject o = c.add<JsonObject>();
    o["nom"] = k.nom;
    o["date"] = date;
    o["heure"] = heure;
    o["annuel"] = k.annuel;
    o["couleur_nom"] = NOMS_COULEURS[k.couleurNom];  // v1.14
    o["couleur"] = NOMS_COULEURS[k.couleur];
    o["vitesse"] = NOMS_VITESSES[k.vitesse];
    o["fond"] = (char *)k.fond;
  }
}

// v1.9 : JSON complet ou rien (texte vide). Quand une connexion sécurisée est
// en cours sur l'autre cœur, la mémoire manque parfois un instant : le texte
// sortait alors TRONQUÉ (constaté : 1 fois sur 25), et enregistré ainsi, il
// aurait fait perdre tous les réglages au redémarrage suivant. La longueur
// est donc vérifiée, avec de nouveaux essais pendant une seconde au plus.
// v1.17 : TOUT (page web), ou l'une des deux parties rangées séparément en
// mémoire NVS : PRINCIPAUX (tout sauf la liste des messages) et MESSAGES.
enum PartieReglages { REGLAGES_TOUT, REGLAGES_PRINCIPAUX, REGLAGES_MESSAGES };
String reglagesEnJson(const Reglages &r, PartieReglages partie = REGLAGES_TOUT) {
  for (int essai = 0; essai < 10; essai++) {
    {
      JsonDocument d;
      reglagesVersJson(r, d);
      if (!d.overflowed()) {
        if (partie == REGLAGES_PRINCIPAUX) d.remove("messages");
        JsonVariantConst v = partie == REGLAGES_MESSAGES ? d["messages"].as<JsonVariantConst>() : d.as<JsonVariantConst>();
        size_t n = measureJson(v);
        String s;
        if (s.reserve(n + 1)) {
          serializeJson(v, s);
          if (s.length() == n) return s;
        }
      }
    }
    delay(100);
  }
  return String();
}

bool lireEntier(JsonVariantConst v, int mini, int maxi, int &dest, const char *nom, String &erreur) {
  if (v.isNull()) return true;  // absent : valeur inchangée
  if (!v.is<int>()) { erreur = String(nom) + " : nombre attendu"; return false; }
  int x = v.as<int>();
  if (x < mini || x > maxi) { erreur = String(nom) + " : entre " + mini + " et " + maxi; return false; }
  dest = x;
  return true;
}

bool codeValide(const char *c) {
  size_t n = strlen(c);
  if (n == 0 || n > 15) return false;
  for (size_t i = 0; i < n; i++) {
    char x = c[i];
    if (!(isalnum((unsigned char)x) || x == '.' || x == '-' || x == '=' || x == '^' || x == '_')) return false;
  }
  return true;
}

// Texte libre (message, nom d'un compte à rebours) : espaces de début et de
// fin retirés, retours à la ligne remplacés par des espaces, longueur limitée.
bool lireTexte(JsonVariantConst v, int maxCaracteres, char *dest, size_t taille, const char *nom, String &erreur) {
  if (!v.is<const char *>()) { erreur = String(nom) + " : texte attendu"; return false; }
  String s = v.as<const char *>();
  for (size_t i = 0; i < s.length(); i++) if ((uint8_t)s[i] < 0x20) s[i] = ' ';
  s.trim();
  if (nbCaracteres(s.c_str()) > maxCaracteres || s.length() >= taille) {
    erreur = String(nom) + " : " + maxCaracteres + " caractères au maximum";
    return false;
  }
  strlcpy(dest, s.c_str(), taille);
  return true;
}

int indiceDans(const char *valeur, const char *const *liste, int n) {
  for (int i = 0; i < n; i++) if (strcmp(valeur, liste[i]) == 0) return i;
  return -1;
}

// Choix dans une liste de noms ; absent = inchangé.
bool lireChoix(JsonVariantConst v, const char *const *liste, int n, int &dest, const char *nom, String &erreur) {
  if (v.isNull()) return true;
  int i = indiceDans(v | "", liste, n);
  if (i < 0) { erreur = String(nom) + " : valeur inconnue"; return false; }
  dest = i;
  return true;
}

bool lireCouleur(JsonVariantConst v, uint32_t &dest, const char *nom, String &erreur) {  // « #RRGGBB »
  if (v.isNull()) return true;
  const char *s = v | "";
  bool ok = strlen(s) == 7 && s[0] == '#';
  for (int i = 1; ok && i < 7; i++) ok = isxdigit((unsigned char)s[i]);
  if (!ok) { erreur = String(nom) + " : couleur #RRGGBB attendue"; return false; }
  dest = strtoul(s + 1, nullptr, 16);
  return true;
}

bool lireDate(const char *s, int &a, int &m, int &j) {  // AAAA-MM-JJ
  if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return false;
  for (int i : {0, 1, 2, 3, 5, 6, 8, 9}) if (!isdigit((unsigned char)s[i])) return false;
  a = atoi(s); m = atoi(s + 5); j = atoi(s + 8);
  static const int JOURS_MOIS[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m < 1 || m > 12 || j < 1) return false;
  bool bissextile = (a % 4 == 0 && a % 100 != 0) || a % 400 == 0;
  return j <= (m == 2 && !bissextile ? 28 : JOURS_MOIS[m - 1]);
}

bool lireHeure(const char *s, int &h, int &mi) {  // HH:MM (ou HH:MM:SS), vide = 00:00
  if (!*s) { h = mi = 0; return true; }
  size_t n = strlen(s);
  if ((n != 5 && n != 8) || s[2] != ':' || !isdigit((unsigned char)s[0]) || !isdigit((unsigned char)s[1]) ||
      !isdigit((unsigned char)s[3]) || !isdigit((unsigned char)s[4])) return false;
  h = atoi(s); mi = atoi(s + 3);
  return h <= 23 && mi <= 59;
}

// Part des réglages « base » et applique ce que contient le JSON, en vérifiant
// chaque valeur. Refuse tout (erreur explicite) au premier problème.
bool reglagesDepuisJson(JsonDocument &d, const Reglages &base, Reglages &r, String &erreur) {
  r = base;

  JsonObject ville = d["ville"];
  if (!ville.isNull()) {
    const char *nom = ville["nom"] | r.villeNom;
    const char *lat = ville["lat"] | r.latitude;
    const char *lon = ville["lon"] | r.longitude;
    char *fin;
    double la = strtod(lat, &fin);
    if (*lat == 0 || *fin != 0 || la < -90 || la > 90) { erreur = "latitude invalide"; return false; }
    double lo = strtod(lon, &fin);
    if (*lon == 0 || *fin != 0 || lo < -180 || lo > 180) { erreur = "longitude invalide"; return false; }
    if (strlen(nom) == 0) { erreur = "nom de ville vide"; return false; }
    strlcpy(r.villeNom, nom, sizeof r.villeNom);
    snprintf(r.latitude, sizeof r.latitude, "%.4f", la);
    snprintf(r.longitude, sizeof r.longitude, "%.4f", lo);
  }

  JsonArray actions = d["actions"];
  if (!actions.isNull()) {
    if (actions.size() > (size_t)MAX_ACTIONS) { erreur = "10 actions au maximum"; return false; }
    r.nbActions = 0;
    for (JsonVariant v : actions) {
      String code = v.as<String>();
      code.trim();
      code.toUpperCase();
      if (!codeValide(code.c_str())) { erreur = "code d'action invalide : " + code; return false; }
      strlcpy(r.actions[r.nbActions++], code.c_str(), sizeof r.actions[0]);
    }
  }

  JsonArray ordre = d["ordre"];
  if (!ordre.isNull()) {
    if (ordre.size() == 0 || ordre.size() > (size_t)MAX_ORDRE) { erreur = "ordre des écrans : 1 à 8 étapes"; return false; }
    r.nbOrdre = 0;
    for (JsonVariant v : ordre) {
      const char *nom = v | "";
      int type = -1;
      for (int t = 0; t < NB_TYPES_ECRAN; t++) if (strcmp(nom, NOMS_ECRANS[t]) == 0) type = t;
      if (type < 0) { erreur = String("écran inconnu : ") + nom; return false; }
      r.ordre[r.nbOrdre++] = type;
    }
  }

  JsonObject du = d["durees"], lu = d["luminosite"], mj = d["maj"];
  if (!lireEntier(du["horloge"], 2, 300, r.dureeHorloge, "durée horloge", erreur)) return false;
  if (!lireEntier(du["meteo"], 2, 300, r.dureePageMeteo, "durée page météo", erreur)) return false;
  if (!lireEntier(du["bourse"], 2, 300, r.dureePageBourse, "durée page bourse", erreur)) return false;
  if (!lireEntier(du["image"], 2, 300, r.dureeImage, "durée image", erreur)) return false;
  if (!lireEntier(du["images_par_passage"], 1, 30, r.imagesParPassage, "images par passage", erreur)) return false;
  if (!lireEntier(lu["jour"], 1, 100, r.lumJourPct, "luminosité de jour", erreur)) return false;
  if (!lireEntier(lu["nuit"], 0, 100, r.lumNuitPct, "luminosité de nuit", erreur)) return false;
  if (!lireEntier(lu["nuit_debut"], 0, 23, r.nuitDebut, "début de nuit", erreur)) return false;
  if (!lireEntier(lu["nuit_fin"], 0, 23, r.nuitFin, "fin de nuit", erreur)) return false;
  if (!lireEntier(mj["meteo"], 5, 180, r.majMeteoMin, "mise à jour météo", erreur)) return false;
  {  // v1.9 : « bourse_s » (secondes) ; « bourse » (minutes) des versions précédentes
    int minutes = 0;
    if (!mj["bourse"].isNull()) {
      if (!lireEntier(mj["bourse"], 1, 60, minutes, "mise à jour bourse", erreur)) return false;
      r.majBourseS = minutes * 60;
    }
    if (!lireEntier(mj["bourse_s"], 30, 3600, r.majBourseS, "mise à jour bourse (secondes)", erreur)) return false;
  }
  JsonVariant graphique = d["bourse_graphique"];
  if (!graphique.isNull()) {
    if (!graphique.is<bool>()) { erreur = "graphique : oui ou non attendu"; return false; }
    r.graphiqueBourse = graphique.as<bool>();
  }

  // --- Style de l'horloge ---
  if (!d["horloge_style"].isNull()) {
    int s = indiceDans(d["horloge_style"] | "", NOMS_STYLES_HORLOGE, NB_STYLES_HORLOGE);
    if (s < 0) { erreur = "style d'horloge inconnu"; return false; }
    r.horlogeStyle = s;
  }
  JsonObject ho = d["horloge"];
  if (!ho.isNull()) {
    if (!lireCouleur(ho["couleur_chiffres"], r.couleurChiffres, "couleur des chiffres", erreur)) return false;
    if (!lireCouleur(ho["couleur_secondes"], r.couleurSecondes, "couleur des secondes", erreur)) return false;
    if (!lireCouleur(ho["couleur_date"], r.couleurDate, "couleur de la date", erreur)) return false;
    JsonVariant mc = ho["blocs_multicolores"];
    if (!mc.isNull()) {
      if (!mc.is<bool>()) { erreur = "blocs multicolores : oui ou non attendu"; return false; }
      r.blocsMulticolores = mc.as<bool>();
    }
    if (!lireChoix(ho["vitesse_blocs"], NOMS_VITESSES, NB_VITESSES, r.vitesseBlocs, "vitesse des blocs", erreur)) return false;
    if (!lireCouleur(ho["couleur_minutes"], r.couleurMinutes, "couleur des minutes", erreur)) return false;
    if (!lireCouleur(ho["couleur_deux_points"], r.couleurDeuxPoints, "couleur des deux-points", erreur)) return false;
    JsonVariant f12 = ho["format_12h"];
    if (!f12.isNull()) {
      if (!f12.is<bool>()) { erreur = "format 12 h : oui ou non attendu"; return false; }
      r.format12h = f12.as<bool>();
    }
    JsonVariant sec = ho["secondes"];  // v1.19
    if (!sec.isNull()) {
      if (!sec.is<bool>()) { erreur = "secondes : oui ou non attendu"; return false; }
      r.afficherSecondes = sec.as<bool>();
    }
  }

  // --- Heure : fuseau et serveur de temps (v1.8) ---
  JsonObject he = d["heure"];
  if (!he.isNull()) {
    if (!he["fuseau"].isNull()) {
      const char *f = he["fuseau"] | "";
      bool connu = false;
      for (int i = 0; i < NB_FUSEAUX; i++) if (strcmp(f, FUSEAUX[i].nom) == 0) connu = true;
      if (!connu) { erreur = "fuseau horaire inconnu"; return false; }
      strlcpy(r.fuseau, f, sizeof r.fuseau);
    }
    if (!he["serveur_ntp"].isNull()) {
      String s = he["serveur_ntp"] | "";
      s.trim();
      if (!s.length()) s = SERVEUR_NTP;
      bool ok = s.length() < sizeof r.serveurNtp;
      for (size_t i = 0; ok && i < s.length(); i++) ok = isalnum((unsigned char)s[i]) || s[i] == '.' || s[i] == '-';
      if (!ok) { erreur = "serveur de temps : nom invalide (ex. pool.ntp.org)"; return false; }
      strlcpy(r.serveurNtp, s.c_str(), sizeof r.serveurNtp);
    }
  }
  if (!lireChoix(d["bourse_periode"], NOMS_PERIODES_BOURSE, NB_PERIODES_BOURSE, r.boursePeriode, "période de la courbe", erreur)) return false;
  JsonVariant mn = lu["mode_nuit"];
  if (!mn.isNull()) {
    if (!mn.is<bool>()) { erreur = "mode nuit : oui ou non attendu"; return false; }
    r.modeNuit = mn.as<bool>();
  }
  if (!lireEntier(du["ephemeride"], 2, 300, r.dureeEphemeride, "durée éphéméride", erreur)) return false;

  if (!lireChoix(d["langue"], NOMS_LANGUES, 2, r.langue, "langue", erreur)) return false;  // v1.10
  if (!lireChoix(d["devise"], NOMS_DEVISES, NB_DEVISES, r.devise, "devise", erreur)) return false;  // v1.11

  // --- Bourse : couleurs, image de fond de la Bourse II (v1.9) ---
  JsonObject bo = d["bourse"];
  if (!bo.isNull()) {
    if (!lireCouleur(bo["couleur_nom"], r.couleurNomBourse, "couleur du nom (bourse)", erreur)) return false;
    if (!lireCouleur(bo["couleur_prix"], r.couleurPrixBourse, "couleur du prix (bourse)", erreur)) return false;
    if (!bo["fond"].isNull()) {
      const char *f = bo["fond"] | "";
      if (!bo["fond"].is<const char *>() || !nomFondValide(f)) { erreur = "image de fond : nom de fichier GIF ou JPG attendu"; return false; }
      strlcpy(r.fondBourse, f, sizeof r.fondBourse);
    }
    JsonVariant an = bo["animations"];  // v1.23 : liste de noms, vide = aucune
    if (!an.isNull()) {
      if (!an.is<JsonArray>()) { erreur = "animations : liste attendue"; return false; }
      int bits = 0;
      for (JsonVariant v : an.as<JsonArray>()) {
        int i = indiceDans(v | "", NOMS_ANIMATIONS_BOURSE, NB_ANIMATIONS_BOURSE);
        if (i < 0) { erreur = "animation inconnue"; return false; }
        bits |= 1 << i;
      }
      r.animationsBourse = bits;
    }
    if (!lireChoix(bo["vitesse_animations"], NOMS_VITESSES_ANIMATIONS, NB_VITESSES_ANIMATIONS, r.vitesseAnimations, "vitesse des animations", erreur)) return false;
    if (!lireEntier(bo["depart_compteur"], 0, 99, r.departCompteur, "départ du compteur", erreur)) return false;
  }
  JsonVariant ap = d["alerte_pluie"];
  if (!ap.isNull()) {
    if (!ap.is<bool>()) { erreur = "alerte pluie : oui ou non attendu"; return false; }
    r.alertePluie = ap.as<bool>();
  }
  JsonObject mu = d["meteo_unites"];
  if (!mu.isNull()) {
    if (!lireChoix(mu["temperature"], NOMS_UNITES_TEMPERATURE, 2, r.uniteTemperature, "unité de température", erreur)) return false;
    if (!lireChoix(mu["vent"], NOMS_UNITES_VENT, 3, r.uniteVent, "unité du vent", erreur)) return false;
    if (!lireChoix(mu["pression"], NOMS_UNITES_PRESSION, 5, r.unitePression, "unité de pression", erreur)) return false;
  }

  // --- Messages défilants (v1.17 : liste « messages ») ---
  if (!lireEntier(du["compte"], 2, 300, r.dureeCompte, "durée compte à rebours", erreur)) return false;
  JsonArray msgs = d["messages"];
  if (!msgs.isNull()) {
    if (msgs.size() > (size_t)MAX_MESSAGES) { erreur = String(MAX_MESSAGES) + " messages au maximum"; return false; }
    r.nbMessages = 0;
    for (JsonObject o : msgs) {
      MessageDefilant m = {};
      m.couleur = MESSAGE_COULEUR;
      m.vitesse = MESSAGE_VITESSE;
      m.jours = 0x7F;
      m.deMinute = m.aMinute = -1;
      String quoi = String("message n°") + (r.nbMessages + 1);
      if (!lireTexte(o["texte"], MAX_CARACTERES_MESSAGE, m.texte, sizeof m.texte, quoi.c_str(), erreur)) return false;
      if (!m.texte[0]) continue;  // message vide : ignoré
      if (!lireChoix(o["couleur"], NOMS_COULEURS, NB_COULEURS, m.couleur, (quoi + ", couleur").c_str(), erreur) ||
          !lireChoix(o["vitesse"], NOMS_VITESSES, NB_VITESSES, m.vitesse, (quoi + ", vitesse").c_str(), erreur)) return false;
      if (!o["jours"].isNull()) {  // « 1111100 » : du lundi au vendredi
        const char *j = o["jours"] | "";
        bool ok = strlen(j) == 7;
        uint8_t b = 0;
        for (int k = 0; ok && k < 7; k++) {
          if (j[k] == '1') b |= 1 << k;
          else if (j[k] != '0') ok = false;
        }
        if (!ok || !b) { erreur = quoi + " : au moins un jour de la semaine"; return false; }
        m.jours = b;
      }
      const char *de = o["de"] | "", *a = o["a"] | "";
      if (de[0] || a[0]) {
        int h1, mi1, h2, mi2;
        if (!de[0] || !a[0] || !lireHeure(de, h1, mi1) || !lireHeure(a, h2, mi2)) {
          erreur = quoi + " : heure de début et heure de fin attendues";
          return false;
        }
        m.deMinute = h1 * 60 + mi1;
        m.aMinute = h2 * 60 + mi2;
        if (m.deMinute == m.aMinute) m.deMinute = m.aMinute = -1;  // identiques : toute la journée
      }
      const char *dDu = o["du"] | "", *dAu = o["au"] | "";
      if (dDu[0] || dAu[0]) {
        if (!dDu[0] || !dAu[0] || !lireDate(dDu, m.aDu, m.mDu, m.jDu) || !lireDate(dAu, m.aAu, m.mAu, m.jAu)) {
          erreur = quoi + " : date de début et date de fin attendues";
          return false;
        }
        m.periode = true;
        m.annuel = o["annuel"] | false;
        if (!m.annuel && m.aAu * 10000L + m.mAu * 100 + m.jAu < m.aDu * 10000L + m.mDu * 100 + m.jDu) {
          erreur = quoi + " : la date de fin est avant celle de début";
          return false;
        }
      }
      r.messages[r.nbMessages++] = m;
    }
  } else {
    // Ancien format (≤ 1.16, réglages enregistrés avant la mise à jour) : un seul « message ».
    JsonObject msg = d["message"];
    if (!msg.isNull() && !msg["texte"].isNull()) {
      MessageDefilant m = {};
      m.couleur = MESSAGE_COULEUR;
      m.vitesse = MESSAGE_VITESSE;
      m.jours = 0x7F;
      m.deMinute = m.aMinute = -1;
      if (!lireTexte(msg["texte"], MAX_CARACTERES_MESSAGE, m.texte, sizeof m.texte, "message", erreur)) return false;
      if (!lireChoix(msg["couleur"], NOMS_COULEURS, NB_COULEURS, m.couleur, "couleur du message", erreur) ||
          !lireChoix(msg["vitesse"], NOMS_VITESSES, NB_VITESSES, m.vitesse, "vitesse du message", erreur)) return false;
      r.nbMessages = 0;
      if (m.texte[0]) r.messages[r.nbMessages++] = m;
    }
  }

  // --- Comptes à rebours ---
  JsonArray comptes = d["comptes"];
  if (!comptes.isNull()) {
    if (comptes.size() > (size_t)MAX_COMPTES) { erreur = String(MAX_COMPTES) + " comptes à rebours au maximum"; return false; }
    r.nbComptes = 0;
    for (JsonObject o : comptes) {
      CompteRebours k = {};
      k.couleurNom = COULEUR_NOM_COMPTE;  // v1.14 : valeurs d'avant si absentes
      k.couleur = COULEUR_DECOMPTE;
      k.vitesse = 1;  // normale
      String quoi = String("compte à rebours n°") + (r.nbComptes + 1);
      if (!lireChoix(o["couleur_nom"], NOMS_COULEURS, NB_COULEURS, k.couleurNom, (quoi + ", couleur du nom").c_str(), erreur) ||
          !lireChoix(o["couleur"], NOMS_COULEURS, NB_COULEURS, k.couleur, (quoi + ", couleur du décompte").c_str(), erreur) ||
          !lireChoix(o["vitesse"], NOMS_VITESSES, NB_VITESSES, k.vitesse, (quoi + ", vitesse").c_str(), erreur)) return false;
      if (!o["fond"].isNull()) {
        const char *f = o["fond"] | "";
        if (!o["fond"].is<const char *>() || !nomFondValide(f)) { erreur = quoi + ", image de fond : nom de fichier GIF ou JPG attendu"; return false; }
        strlcpy(k.fond, f, sizeof k.fond);
      }
      if (!lireTexte(o["nom"], MAX_CARACTERES_NOM, k.nom, sizeof k.nom, (quoi + ", nom").c_str(), erreur)) return false;
      if (!k.nom[0]) { erreur = quoi + " : nom vide"; return false; }
      k.annuel = o["annuel"] | false;
      if (!lireDate(o["date"] | "", k.annee, k.mois, k.jour)) { erreur = quoi + " : date invalide"; return false; }
      // L'horloge de l'ESP32 s'arrête en 2038 ; l'année d'un compte annuel ne sert pas.
      if (k.annuel ? (k.annee < 1900 || k.annee > 2099) : (k.annee < 2020 || k.annee > 2037)) {
        erreur = quoi + (k.annuel ? " : année invalide" : " : année entre 2020 et 2037");
        return false;
      }
      if (!lireHeure(o["heure"] | "", k.heure, k.minute)) { erreur = quoi + " : heure invalide"; return false; }
      r.comptes[r.nbComptes++] = k;
    }
  }
  return true;
}

// --- Mémoire NVS ------------------------------------------------------------

// v1.12 : false tant que rien n'a été enregistré (la page passe alors en
// anglais d'elle-même si le navigateur n'est pas en français).
bool reglagesEnregistres = false;

// v1.14 : copie de travail des réglages, sur le tas le temps d'un chargement ou
// d'un enregistrement. Avec 8 comptes à rebours, Reglages dépasse 2 Ko : deux
// copies sur la pile de la boucle (8 Ko en tout) auraient été risquées.
Reglages *nouveauxReglages() { return new (std::nothrow) Reglages(); }

void chargerReglages() {
  reglagesParDefaut(reglages);
  Preferences p;
  if (!p.begin("pixelfr", true)) return;  // jamais enregistré : valeurs par défaut
  String texte = p.getString("reglages", "");
  String messages = p.getString("messages", "");  // v1.17 : rangés à part
  p.end();
  if (texte.isEmpty()) return;
  reglagesEnregistres = true;
  std::unique_ptr<Reglages> lus(nouveauxReglages());
  if (!lus) return;
  JsonDocument d;
  String erreur;
  if (deserializeJson(d, texte)) return;
  if (messages.length()) {  // absente : réglages d'avant la v1.17 (« message » unique, repris tel quel)
    JsonDocument dm;
    if (!deserializeJson(dm, messages) && dm.is<JsonArray>()) d["messages"] = dm.as<JsonArray>();
  }
  if (reglagesDepuisJson(d, reglages, *lus, erreur)) reglages = *lus;
  langue = reglages.langue;  // v1.10
}

bool enregistrerReglages() {
  // v1.9 : jamais de texte tronqué dans la mémoire ; v1.17 : deux parties
  String principal = reglagesEnJson(reglages, REGLAGES_PRINCIPAUX);
  String messages = reglagesEnJson(reglages, REGLAGES_MESSAGES);
  if (principal.isEmpty() || messages.isEmpty()) return false;
  Preferences p;
  if (!p.begin("pixelfr", false)) return false;
  bool ok = p.putString("messages", messages) == messages.length() &&
            p.putString("reglages", principal) == principal.length();
  p.end();
  if (ok) reglagesEnregistres = true;
  return ok;
}

void effacerReglagesEnregistres() {
  Preferences p;
  if (p.begin("pixelfr", false)) {
    p.remove("reglages");
    p.remove("messages");  // v1.17
    p.end();
  }
  reglagesEnregistres = false;
}
