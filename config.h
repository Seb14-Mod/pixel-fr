// ════════════════════════════════════════════════════════════════════════
//  VALEURS PAR DÉFAUT du firmware « pixel-fr ».
//  Depuis la version 1.2, les réglages se modifient sur la page web
//  http://<adresse de l'appareil>/reglages (enregistrés dans l'appareil).
//  Ce fichier ne sert qu'au premier démarrage et au bouton « Revenir aux
//  valeurs par défaut ».
// ════════════════════════════════════════════════════════════════════════
#pragma once

// v1.12 : un fichier config-perso.h (facultatif, non publié) peut fournir sa
// propre ville et sa propre liste d'actions ; sinon, valeurs neutres ci-dessous.
#if __has_include("config-perso.h")
#include "config-perso.h"
#else
// --- Ville de la météo (coordonnées, données Open-Meteo) ------------------
#define VILLE_NOM        "Paris"
#define VILLE_LATITUDE   "48.8566"
#define VILLE_LONGITUDE  "2.3522"

// --- Actions et actifs (codes Yahoo Finance), 10 au plus ------------------
// Les cours cotés dans une autre devise sont CONVERTIS dans la devise
// d'affichage (signe ≈). Les taux de change (« …=X ») et les indices
// (« ^… ») restent tels quels.
static const char *const ACTIONS[] = {
  "^FCHI",     // CAC 40
  "^GSPC",     // S&P 500
  "AAPL",      // Apple
  "MSFT",      // Microsoft
  "NVDA",      // Nvidia
  "AIR.PA",    // Airbus
  "EURUSD=X",  // euro → dollar
  "GC=F"       // or
};
#endif

// --- Fuseau horaire (nom de la liste FUSEAUX de reglages.h) et serveur de
// temps ; heure d'été automatique ---------------------------------------
#define FUSEAU_HORAIRE   "Europe/Paris"
#define SERVEUR_NTP      "pool.ntp.org"
#define FORMAT_12H       false

// --- Ordre des écrans et durées (secondes) --------------------------------
// Écrans possibles : ECRAN_HORLOGE, ECRAN_METEO, ECRAN_BOURSE, ECRAN_IMAGES,
// ECRAN_MESSAGE, ECRAN_COMPTE, ECRAN_EPHEMERIDE, ECRAN_BOURSE2 (réglables sur la page web)
#define ORDRE_ECRANS { ECRAN_HORLOGE, ECRAN_METEO, ECRAN_HORLOGE, ECRAN_BOURSE, ECRAN_HORLOGE, ECRAN_IMAGES }
#define DUREE_HORLOGE_S       15
#define DUREE_PAGE_METEO_S     5   // 3 pages : actuel, détails, 3 jours
#define DUREE_PAGE_BOURSE_S    4   // une page par action
#define DUREE_IMAGE_S          8
#define IMAGES_PAR_PASSAGE     3   // images montrées à chaque passage
#define GRAPHIQUE_BOURSE    true   // courbe de la journée sous chaque cours
#define IMAGES_IGNOREES        "dash"  // images dont le nom commence ainsi
#define DUREE_COMPTE_S         6   // une page par compte à rebours
#define HORLOGE_STYLE          4   // 0 classique 1 blocs 2 morphing 3 météo (v1.7) 4 alterner
#define DUREE_EPHEMERIDE_S     6   // 2 pages : fête du jour, soleil et lune (v1.7)
#define ALERTE_PLUIE        true   // « Pluie dans 20 min » entre deux écrans (v1.7)
// Couleurs des horloges (v1.6), en 0xRRGGBB
#define COULEUR_CHIFFRES  0x00C8FF  // heures (cyan)
#define COULEUR_MINUTES   0x00C8FF  // minutes (v1.8)
#define COULEUR_DEUX_POINTS 0x00C8FF  // deux-points (v1.8)
#define COULEUR_SECONDES  0x3C78FF  // secondes et barre des secondes (bleu)
#define COULEUR_DATE      0xFFFFFF  // date (blanc)
#define BLOCS_MULTICOLORES  true    // horloge « blocs » : blocs de toutes les couleurs
#define VITESSE_BLOCS          1    // 0 lente 1 normale 2 rapide

// --- Unités de la météo (v1.6) ----------------------------------------------
#define UNITE_TEMPERATURE      0    // 0 °C, 1 °F
#define UNITE_VENT             0    // 0 km/h, 1 m/s, 2 mph
#define UNITE_PRESSION         4    // 0 hPa, 1 mmHg, 2 inHg, 3 kPa, 4 non affichée (v1.8)
#define BOURSE_PERIODE         0    // courbe : 0 jour, 1 5 jours, 2 mois, 3 6 mois, 4 an (v1.8)
#define MODE_NUIT           true    // luminosité de nuit aux heures choisies (v1.8)

#define LANGUE                 0    // 0 français, 1 anglais (v1.10)
#define DEVISE                 0    // devise d'affichage des cours (v1.11) : indice dans DEVISES (reglages.h), 0 = euro

// --- Bourse (v1.9) ----------------------------------------------------------
#define COULEUR_NOM_BOURSE  0xFFC800  // nom de la société (jaune)
#define COULEUR_PRIX_BOURSE 0xFFFFFF  // prix (blanc)
#define FOND_BOURSE         ""        // image de fond de la « Bourse II » (nom dans /image), vide = noir
#define ANIMATIONS_BOURSE   0x3F      // v1.23 : les 6 animations des cours (bits ANIM_… de reglages.h), 0 = aucune
#define DEPART_COMPTEUR     0         // v1.23 : le compteur part de ce pourcentage du cours (0 = de zéro, 0 à 99)
#define VITESSE_ANIMATIONS  2         // v1.23 : 0 très lente (×3), 1 lente (×2,2), 2 normale (×1,5), 3 rapide (×1)

// --- Message défilant (v1.4) : vide par défaut ----------------------------
#define MESSAGE_COULEUR        6   // 0 blanc 1 jaune 2 cyan 3 vert 4 orange 5 rouge 6 arc-en-ciel
#define MESSAGE_VITESSE        1   // 0 lente 1 normale 2 rapide

// --- Luminosité (en %) et mode nuit -----------------------------------------
#define LUMINOSITE_JOUR_PCT   10
#define LUMINOSITE_NUIT_PCT    3
#define NUIT_DEBUT_H      22
#define NUIT_FIN_H         7

// --- Fréquence de mise à jour des données -----------------------------------
#define MAJ_METEO_MIN     15   // minutes
#define MAJ_BOURSE_S     120   // secondes (v1.9 : 30 s au plus souvent, comme GeekMagic)
