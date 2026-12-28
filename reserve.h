// Bloc de mémoire réservé dès l'allumage (v1.23), partagé entre les connexions
// sécurisées et le décodeur d'images, qui ne servent pas en même temps (relais,
// voir commun.h).
//
// Une connexion sécurisée demande deux tampons de 16717 octets, chacun d'UN
// SEUL TENANT. Après des heures de marche, la mémoire est morcelée : le
// 24/12/2026, 79 Ko étaient libres mais le plus grand morceau faisait 16372
// octets → 6 cours ratés (« SSL - Memory allocation failed »). Ici, la place
// est réservée une fois pour toutes et ne peut plus se morceler. Le reste
// (bloc déjà pris, autre taille) passe par le tas, comme avant.
#pragma once
#include "commun.h"
#include <mbedtls/platform.h>

// Celles du système. Leur en-tête (esp_mem.h) les déclare sans extern "C" :
// on les atteint par leur vrai nom.
void *callocSysteme(size_t n, size_t taille) __asm__("esp_mbedtls_mem_calloc");
void freeSysteme(void *p) __asm__("esp_mbedtls_mem_free");

static const size_t TAILLE_TAMPON_TLS = 16720;  // 16717 arrondi au multiple de 4
alignas(4) uint8_t blocReserve[2 * TAILLE_TAMPON_TLS];
bool tamponTlsPris[2] = {false, false};
bool blocPrisParImage = false;
portMUX_TYPE verrouBloc = portMUX_INITIALIZER_UNLOCKED;
// Diagnostic (/memoire.json) : grands tampons TLS servis par le bloc / par le tas.
uint32_t nbTamponsReserve = 0, nbTamponsTas = 0;

void *allouerTls(size_t n, size_t taille) {
  // (n et taille viennent de mbedTLS ; un produit trop grand part au tas, qui refuse)
  bool grand = taille && n <= TAILLE_TAMPON_TLS / taille && n * taille > 16384;
  if (grand) {
    int k = -1;
    portENTER_CRITICAL(&verrouBloc);
    if (!blocPrisParImage) k = !tamponTlsPris[0] ? 0 : (!tamponTlsPris[1] ? 1 : -1);
    if (k >= 0) { tamponTlsPris[k] = true; nbTamponsReserve++; }
    else nbTamponsTas++;
    portEXIT_CRITICAL(&verrouBloc);
    if (k >= 0) {
      uint8_t *p = blocReserve + k * TAILLE_TAMPON_TLS;
      memset(p, 0, TAILLE_TAMPON_TLS);  // « calloc » : la zone est rendue à zéro
      return p;
    }
  }
  return callocSysteme(n, taille);
}

void libererTls(void *p) {
  uint8_t *o = (uint8_t *)p;
  if (o >= blocReserve && o < blocReserve + sizeof blocReserve) {
    portENTER_CRITICAL(&verrouBloc);
    tamponTlsPris[(o - blocReserve) / TAILLE_TAMPON_TLS] = false;
    portEXIT_CRITICAL(&verrouBloc);
    return;
  }
  freeSysteme(p);
}

// Tout le bloc pour le décodeur d'images ; nullptr si une connexion s'en sert.
uint8_t *prendreBlocImage() {
  portENTER_CRITICAL(&verrouBloc);
  bool libre = !blocPrisParImage && !tamponTlsPris[0] && !tamponTlsPris[1];
  if (libre) blocPrisParImage = true;
  portEXIT_CRITICAL(&verrouBloc);
  return libre ? blocReserve : nullptr;
}

void rendreBlocImage() {
  portENTER_CRITICAL(&verrouBloc);
  blocPrisParImage = false;
  portEXIT_CRITICAL(&verrouBloc);
}

// Avant toute connexion (setup).
bool installerReserve() { return mbedtls_platform_set_calloc_free(allouerTls, libererTls) == 0; }
