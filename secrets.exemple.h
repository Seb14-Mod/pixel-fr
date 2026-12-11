// FACULTATIF. Pour compiler un firmware qui connaît déjà votre WiFi, copiez ce
// fichier en « secrets.h » (jamais publié : voir .gitignore) et remplissez-le.
// Sans secrets.h, l'écran reprend le WiFi du firmware GeekMagic, ou bien
// ouvre son point d'accès « Pixel-XXXX » pour que vous choisissiez le réseau.
//
// OPTIONAL. To build a firmware that already knows your WiFi, copy this file
// to "secrets.h" (never published: see .gitignore) and fill it in. Without
// secrets.h, the display reuses the GeekMagic firmware's WiFi, or opens its
// "Pixel-XXXX" access point so you can choose the network.
#pragma once
#define WIFI_SSID "nom-du-reseau"
#define WIFI_MDP  "mot-de-passe"
