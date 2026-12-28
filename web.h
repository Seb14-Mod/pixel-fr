// Page web de l'appareil : état, écran suivant, redémarrage et surtout la
// MISE À JOUR de secours (/update), toujours disponible.
#pragma once
#include <WebServer.h>
#include <Update.h>
#include <lwip/sockets.h>  // v1.9 : envoi non bloquant des images (send, MSG_DONTWAIT)
#include <errno.h>
#include "page-reglages.h"
#include "langue-en.h"  // v1.10 : dictionnaire de la page en anglais (produit par generer-langue-en.cjs)
#include "page-installation.h"  // v1.12 : configuration du WiFi (point d'accès)

WebServer serveur(80);
String erreurMaj;
String echapperJson(const String &s);  // plus bas
char etapeAvantRedemarrage[64] = "";  // v1.9 : rempli au démarrage après un redémarrage forcé (pixel-fr.ino)

// Cause du dernier démarrage, telle que la puce l'a enregistrée (diagnostic).
const char *causeDemarrage() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "mise sous tension";
    case ESP_RST_SW: return "redemarrage demande";
    case ESP_RST_PANIC: return "plantage";
    case ESP_RST_INT_WDT: return "chien de garde (interruptions)";
    case ESP_RST_TASK_WDT: return "chien de garde (tache bloquee)";
    case ESP_RST_WDT: return "chien de garde";
    case ESP_RST_BROWNOUT: return "baisse de tension";
    case ESP_RST_DEEPSLEEP: return "reveil";
    default: return "autre";
  }
}

String jsonEtat() {
  char tampon[200];
  String j;
  // v1.8.1 : une seule réservation (sinon, mémoire juste, des champs pouvaient
  // manquer) ; v1.9 : plus grande (10 noms longs) et réessayée une seconde au plus.
  for (int essai = 0; essai < 10 && !j.reserve(3600); essai++) delay(100);  // v1.22 : + plantage
  j = "{";
  j += "\"firmware\":\"" + String(VERSION_FIRMWARE) + "\"";
  j += ",\"valide\":" + String(firmwareValide ? "true" : "false");
  struct tm t;
  if (heureLocale(t)) {
    strftime(tampon, sizeof tampon, "%d/%m/%Y %H:%M:%S", &t);
    j += ",\"heure\":\"" + String(tampon) + "\"";
  }
  j += ",\"ecran\":\"" + String(nomEcranAffiche()) + "\"";
  j += ",\"page\":" + String(sousPage);  // v1.23 : page de l'écran (ex. n° d'action de la bourse, depuis 0)
  j += ",\"ecran_initialise\":" + String(ecranOk ? "true" : "false");
  j += ",\"ecran_eteint\":" + String(ecranEteint ? "true" : "false");
  j += ",\"images\":" + String(nbImages);
  j += ",\"image_affichee\":\"" + imageAffichee + "\"";
  j += ",\"systeme_fichiers\":" + String(systemeFichiersOk ? "true" : "false");
  j += ",\"luminosite\":{\"mode\":\"" + String(estLaNuit() ? "nuit" : "jour") + "\"";
  j += ",\"apercu\":" + String(apercuEnCours() ? "true" : "false");
  j += ",\"valeur_sur_255\":" + String(luminositeActuelle()) + "}";

  Meteo m;
  copierMeteo(m);
  if (m.ok) {
    snprintf(tampon, sizeof tampon, ",\"meteo\":{\"temperature\":%.1f,\"code\":%d,\"age_s\":%lu}",
             m.temperature, m.code, (unsigned long)((millis() - m.majMillis) / 1000));
    j += tampon;
  } else {
    j += ",\"meteo\":null";
  }

  // v1.9 : âge de la dernière mise à jour complète des cours (-1 = jamais)
  j += ",\"bourse_age_s\":" + String(bourseMajMillis ? (long)((millis() - bourseMajMillis) / 1000) : -1L);
  j += ",\"bourse\":[";
  for (int i = 0; i < reglages.nbActions; i++) {
    Actif a;
    copierActif(i, a);
    snprintf(tampon, sizeof tampon, "%s{\"code\":\"%s\",\"ok\":%s,\"tente\":%s,\"nom\":\"%s\",\"prix\":%.3f,\"variation\":%.2f,\"converti\":%s,\"devise\":\"%s\",\"unite\":\"%s\"}",
             i ? "," : "", reglages.actions[i], a.ok ? "true" : "false", a.tente ? "true" : "false",
             a.nom, a.prix, a.variation, a.converti ? "true" : "false", a.deviseOrigine, a.unite);
    j += tampon;
  }
  j += "]";
  j += ",\"derniere_erreur\":\"" + String(derniereErreur) + "\"";
  j += ",\"wifi\":\"" + (modeSecours ? "point d'acces " + String(nomPointAcces) : String("connecte")) + "\"";
  j += ",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  {  // v1.7 : alerte pluie et notifications
    int minutes = 0;
    float intensite = 0;
    bool attendue = m.ok && pluieAttendue(m, minutes, intensite);
    snprintf(tampon, sizeof tampon, ",\"pluie\":{\"alerte\":%s,\"attendue\":%s,\"dans_min\":%d,\"mm_par_15min\":%.1f}",
             reglages.alertePluie ? "true" : "false", attendue ? "true" : "false", attendue ? minutes : -1, intensite);
    j += tampon;
    j += ",\"notifications_en_attente\":" + String(nbNotifications);
  }
  j += ",\"memoire_libre\":" + String(ESP.getFreeHeap());
  j += ",\"en_marche_s\":" + String(millis() / 1000);
  j += ",\"cause_demarrage\":\"" + String(causeDemarrage()) + "\"";
  // v1.8 : WiFi (jamais le mot de passe)
  j += ",\"wifi_ssid\":\"" + echapperJson(WiFi.SSID()) + "\"";
  j += ",\"wifi_source\":\"" + String(wifiSource) + "\"";
  j += ",\"wifi_echec\":\"" + echapperJson(wifiEchec) + "\"";
  j += ",\"wifi_enregistre\":\"" + echapperJson(reseauEnregistrePresent ? reseauEnregistre.ssid : "") + "\"";
  j += ",\"memoire_bloc_max\":" + String(ESP.getMaxAllocHeap());
  // v1.9 : si le chien de garde a redémarré l'appareil, ce qui était en cours ;
  // date de compilation et emplacement utilisé (distingue deux versions identiques)
  j += ",\"etape_avant_redemarrage\":\"" + echapperJson(etapeAvantRedemarrage) + "\"";
  j += ",\"compile\":\"" __DATE__ " " __TIME__ "\"";
  const esp_partition_t *p = esp_ota_get_running_partition();
  j += ",\"emplacement\":\"" + String(p ? p->label : "?") + "\"";
  j += ",\"cause_code\":" + String((int)esp_reset_reason());
  j += jsonPlantage();  // v1.22 : où le plantage a eu lieu (plantage.h)
  j += jsonJournalFichiers();  // (version de diagnostic seulement)
  j += ",\"memoire_min\":" + String(ESP.getMinFreeHeap());
  j += ",\"https\":{\"reussies\":" + String(nbReussitesHttps) + ",\"echecs\":" + String(nbEchecsHttps) + "}";
  // v1.12 : point d'accès de configuration (jamais son mot de passe : il est sur
  // l'écran), réseau repris de GeekMagic (nom seulement), réglages déjà enregistrés ?
  // v1.23 : coupures du WiFi et relances (reseau.h, surveillerWifi)
  j += ",\"wifi_coupures\":" + String(nbCoupuresWifi) + ",\"wifi_raison\":" + String(raisonCoupureWifi) +
       ",\"wifi_relances\":" + String(nbRelancesWifi) + ",\"wifi_duree_coupure_s\":" + String(dureeCoupureWifi);
  j += ",\"point_acces\":{\"actif\":" + String(modeSecours ? "true" : "false") + ",\"nom\":\"" + String(nomPointAcces) +
       "\",\"telephones\":" + String(modeSecours ? WiFi.softAPgetStationNum() : 0) + "}";
  j += ",\"wifi_geekmagic\":\"" + echapperJson(wifiGeekMagic) + "\"";
  j += ",\"reglages_enregistres\":" + String(reglagesEnregistres ? "true" : "false");
  // v1.17 : marge de pile au plus bas (octets) : tâche réseau, boucle principale
  if (tacheReseauPoignee) j += ",\"pile_reseau_libre\":" + String(uxTaskGetStackHighWaterMark(tacheReseauPoignee));
  j += ",\"pile_boucle_libre\":" + String(uxTaskGetStackHighWaterMark(nullptr));
  // v1.18 : relances de mise à jour vues au démarrage ; images non ouvertes faute de mémoire
  j += ",\"maj_relances\":" + String(relancesVues);
  j += ",\"images_memoire_refusees\":" + String(nbEchecsMemoireImage);
  j += ",\"fonds_figes\":" + String(nbFondsFiges);  // v1.23
  j += ",\"images_repoussees\":" + String(nbImagesRepoussees);  // v1.23
  // v1.17 : message à l'écran, infos du moment remplacées (diagnostic)
  if (typeAffiche == ECRAN_MESSAGE) j += ",\"message_affiche\":\"" + echapperJson(messageAffiche) + "\"";
  j += "}";
  return j;
}

// Page de secours (/secours) : simple, sans JavaScript indispensable, toujours
// là pour installer un firmware si la page principale avait un problème.
// v1.12 : en français ou en anglais selon la langue de l'écran.
void pageSecours() {
  String h = String(F("<!doctype html><html lang='")) + T("fr", "en") +
             F("'><head><meta charset='utf-8'>"
               "<meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<title>Pixel Display</title><style>"
               "body{font-family:system-ui,sans-serif;background:#14161a;color:#e8eaed;max-width:720px;margin:0 auto;padding:16px}"
               "h1{color:#00c8ff;font-size:21px}h2{font-size:16px;margin-top:24px}"
               "pre{background:#0d0f12;padding:12px;border-radius:8px;overflow:auto;font-size:13px}"
               "a.b,button{display:inline-block;background:#262a32;color:#e8eaed;border:1px solid #333944;"
               "border-radius:6px;padding:8px 14px;text-decoration:none;margin:4px 4px 0 0;font-size:14px;cursor:pointer}"
               "</style></head><body><h1>Pixel Display <small style='color:#999'>");
  h += T("page de secours", "fallback page");
  h += F("</small></h1><a class='b' href='/reglages' style='background:#0091bd;border-color:#0091bd'>");
  h += T("Page principale", "Main page");
  h += F("</a><a class='b' href='/installation'>WiFi</a><a class='b' href='/suivant'>");
  h += T("Écran suivant", "Next screen");
  h += F("</a><a class='b' href='/redemarrer' onclick=\"return confirm(this.dataset.q)\" data-q='");
  h += T("Redémarrer ?", "Restart?");
  h += F("'>");
  h += T("Redémarrer", "Restart");
  h += F("</a><h2>");
  h += T("État", "Status");
  h += F("</h2><pre id='e'>");
  h += jsonEtat();
  h += F("</pre><h2>");
  h += T("Mise à jour du firmware", "Firmware update");
  h += F("</h2><form method='POST' action='/update' enctype='multipart/form-data'>"
         "<input type='file' name='firmware' accept='.bin'> <button>");
  h += T("Installer", "Install");
  h += F("</button></form><p style='color:#999;font-size:13px'>");
  h += T("Pour revenir au firmware d'origine : installer ici le fichier .bin officiel de GeekMagic.",
         "To go back to the original firmware: install GeekMagic's official .bin file here.");
  h += F("</p><script>const e=document.getElementById('e');try{e.textContent=JSON.stringify(JSON.parse(e.textContent),null,2)}catch(x){}</script>"
         "</body></html>");
  serveur.send(200, "text/html; charset=utf-8", h);
}

// v1.12 : un redémarrage demandé depuis une page (nouveau WiFi, mise à jour…)
// prouve que ce firmware fonctionne : il est validé d'abord. Sinon, avant
// validation, le chargeur de démarrage reviendrait au firmware précédent.
void validerSiEnAttente() {
  if (!firmwareValide && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) firmwareValide = true;
}

// v1.12 : requête arrivée par le point d'accès (téléphone en configuration) ?
bool viaPointAcces() {
  return modeSecours && serveur.client().localIP() == WiFi.softAPIP();
}

void finMiseAJour() {
  bool ok = !Update.hasError() && erreurMaj.length() == 0;
  serveur.sendHeader("Connection", "close");
  serveur.send(ok ? 200 : 500, "text/plain; charset=utf-8", ok ? "SUCCESS" : "FAIL " + erreurMaj);
  if (ok) {
    delay(500);
    redemarrer();  // v1.9 : voir commun.h
  }
}

void recevoirMiseAJour() {
  HTTPUpload &envoi = serveur.upload();
  noterEtape("web mise a jour du firmware");
  feedLoopWDT();  // v1.9 : l'envoi complet peut durer plus que le chien de garde
  if (envoi.status == UPLOAD_FILE_START) {
    erreurMaj = "";
    // ESP-IDF refuse une mise à jour tant que le firmware n'est pas validé :
    // une mise à jour demandée exprès vaut validation.
    validerSiEnAttente();
    arreterImage();
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) erreurMaj = Update.errorString();
  } else if (envoi.status == UPLOAD_FILE_WRITE) {
    if (erreurMaj.length() == 0 && Update.write(envoi.buf, envoi.currentSize) != envoi.currentSize) {
      erreurMaj = Update.errorString();
    }
  } else if (envoi.status == UPLOAD_FILE_END) {
    if (erreurMaj.length() == 0 && !Update.end(true)) erreurMaj = Update.errorString();
  } else if (envoi.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    erreurMaj = "envoi interrompu";
  }
}

// --- Images (v1.6) : liste, envoi, suppression, affichage immédiat ---------

static const size_t TAILLE_MAX_IMAGE = 600 * 1024;  // par fichier
static const size_t RESERVE_LIBRE = 64 * 1024;      // toujours laissé libre
static const char *const FICHIER_ENVOI = "/image/.envoi";  // invisible tant que l'envoi n'est pas fini

String echapperJson(const String &s) {
  String r;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { r += '\\'; r += c; }
    else if ((uint8_t)c < 0x20) r += ' ';
    else r += c;
  }
  return r;
}

String decoderUrl(const String &s) {  // %20 → espace, etc.
  String r;
  for (size_t i = 0; i < s.length(); i++) {
    if (s[i] == '%' && i + 2 < s.length() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) {
      char h[3] = {s[i + 1], s[i + 2], 0};
      r += (char)strtol(h, nullptr, 16);
      i += 2;
    } else r += s[i];
  }
  return r;
}

// Nom de fichier existant dans /image → chemin complet ; refuse tout le reste.
bool cheminImage(const String &nom, String &chemin) {
  if (nom.length() == 0 || nom.length() > 60 || nom[0] == '.' || nom.indexOf('/') >= 0 || nom.indexOf('\\') >= 0) return false;
  chemin = "/image/" + nom;
  return true;
}

// Nom d'un fichier envoyé : lettres, chiffres, « . - _ » ; GIF ou JPG ; jamais
// « dash… » (ces images-là sont ignorées par l'affichage).
String nomImageEnvoyee(String nom) {
  int barre = max(nom.lastIndexOf('/'), nom.lastIndexOf('\\'));
  if (barre >= 0) nom = nom.substring(barre + 1);
  String r;
  for (size_t i = 0; i < nom.length(); i++) {
    char c = nom[i];
    r += (isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_') ? c : '_';
  }
  while (r.startsWith(".")) r.remove(0, 1);
  if (!extensionImage(r)) return "";
  if (r.length() > 40) r = r.substring(r.length() - 40);
  if (r.startsWith(IMAGES_IGNOREES)) r = "img-" + r;
  return r;
}

String jsonImages() {
  size_t total = systemeFichiersOk ? LittleFS.totalBytes() : 0, utilise = systemeFichiersOk ? LittleFS.usedBytes() : 0;
  String j;
  j.reserve(200 + MAX_IMAGES * 80);  // v1.9 : une seule réservation
  j = "{\"total\":" + String(total) + ",\"utilise\":" + String(utilise) +
             ",\"affichee\":\"" + echapperJson(imageAffichee) + "\",\"images\":[";
  File dossier = systemeFichiersOk ? LittleFS.open("/image") : File();
  bool premier = true;
  if (dossier && dossier.isDirectory()) {
    for (File f = dossier.openNextFile(); f; f = dossier.openNextFile()) {
      String nom = f.name();
      int barre = nom.lastIndexOf('/');
      if (barre >= 0) nom = nom.substring(barre + 1);
      if (!f.isDirectory() && !nom.startsWith(".")) {
        j += String(premier ? "" : ",") + "{\"nom\":\"" + echapperJson(nom) + "\",\"taille\":" + String(f.size()) +
             ",\"ignoree\":" + (nom.startsWith(IMAGES_IGNOREES) || !extensionImage(nom) ? "true" : "false") + "}";
        premier = false;
      }
      f.close();
    }
  }
  if (dossier) dossier.close();
  return j + "]}";
}

File fichierEnvoi;
String nomEnvoi, erreurEnvoi;
size_t libreAuDepart = 0, recuEnvoi = 0;

void recevoirImage() {
  HTTPUpload &e = serveur.upload();
  noterEtape("web envoi d'image");
  feedLoopWDT();
  if (e.status == UPLOAD_FILE_START) {
    erreurEnvoi = "";
    recuEnvoi = 0;
    nomEnvoi = nomImageEnvoyee(e.filename);
    if (!systemeFichiersOk) erreurEnvoi = "mémoire des images indisponible";
    else if (!nomEnvoi.length()) erreurEnvoi = "seules les images GIF et JPG sont acceptées";
    else {
      libreAuDepart = LittleFS.totalBytes() - LittleFS.usedBytes();
      if (!LittleFS.exists("/image")) LittleFS.mkdir("/image");
      fichierEnvoi = LittleFS.open(FICHIER_ENVOI, "w");
      if (!fichierEnvoi) erreurEnvoi = "écriture impossible";
    }
  } else if (e.status == UPLOAD_FILE_WRITE) {
    if (erreurEnvoi.length()) return;
    recuEnvoi += e.currentSize;
    if (recuEnvoi > TAILLE_MAX_IMAGE) erreurEnvoi = "image trop grosse (600 Ko au maximum)";
    else if (recuEnvoi + RESERVE_LIBRE > libreAuDepart) erreurEnvoi = "plus assez de place : supprimez des images";
    else if (fichierEnvoi.write(e.buf, e.currentSize) != e.currentSize) erreurEnvoi = "écriture impossible";
  } else if (e.status == UPLOAD_FILE_END) {
    if (fichierEnvoi) fichierEnvoi.close();
    if (!erreurEnvoi.length()) {
      String dest = "/image/" + nomEnvoi;
      bool affichee = imageAffichee == dest;
      if (affichee) arreterImage();
      LittleFS.remove(dest);  // remplace une image du même nom
      if (!LittleFS.rename(FICHIER_ENVOI, dest)) erreurEnvoi = "enregistrement impossible";
      listerImages();
      if (affichee) passerEcranSuivant();
    }
    if (erreurEnvoi.length()) LittleFS.remove(FICHIER_ENVOI);
  } else if (e.status == UPLOAD_FILE_ABORTED) {
    if (fichierEnvoi) fichierEnvoi.close();
    LittleFS.remove(FICHIER_ENVOI);
    erreurEnvoi = "envoi interrompu";
  }
}

void repondre(bool ok, const String &erreur, const String &enPlus = "") {
  if (ok) serveur.send(200, "application/json; charset=utf-8", "{\"ok\":true" + enPlus + "}");
  else serveur.send(400, "application/json; charset=utf-8", "{\"ok\":false,\"erreur\":\"" + echapperJson(erreur) + "\"}");
}

// Réglages en JSON pour la page (v1.9) : complets ou un message d'erreur clair,
// jamais tronqués ; « enveloppe » = {"ok":true,"reglages":{…}}, envoyé en
// trois morceaux plutôt que recopié dans un second texte.
void envoyerReglagesJson(bool enveloppe) {
  String s = reglagesEnJson(reglages);
  if (s.isEmpty()) { repondre(false, "mémoire momentanément pleine : rechargez la page dans quelques secondes"); return; }
  if (!enveloppe) { serveur.send(200, "application/json; charset=utf-8", s); return; }
  static const char DEBUT[] = "{\"ok\":true,\"reglages\":";
  serveur.setContentLength(strlen(DEBUT) + s.length() + 1);
  serveur.send(200, "application/json; charset=utf-8", DEBUT);
  serveur.sendContent(s);
  serveur.sendContent("}");
}

void finEnvoiImage() {
  repondre(erreurEnvoi.length() == 0, erreurEnvoi, ",\"nom\":\"" + echapperJson(nomEnvoi) + "\"");
}

const char *typeImage(const String &chemin) {
  String n = chemin;
  n.toLowerCase();
  return n.endsWith(".gif") ? "image/gif" : n.endsWith(".png") ? "image/png" : "image/jpeg";
}

// Envoie un fichier image au navigateur (vignettes), par morceaux et sans
// jamais attendre longtemps (v1.9). Avant, streamFile() pouvait bloquer toute
// la boucle (écran figé, page muette) si le navigateur ne lisait plus : chaque
// morceau réessayait jusqu'à 10 s. Ici, envoi non bloquant : un client qui
// n'avance plus pendant 3 s, ou qui dépasse 20 s en tout, est abandonné.
void envoyerFichierImage(File &f, const String &chemin) {
  uint8_t tamponEnvoi[1436];  // sur la pile de la boucle (8 Ko) : rien de réservé en permanence
  snprintf(etapeBoucle, sizeof etapeBoucle, "web vignette %s", chemin.c_str());
  serveur.sendHeader("Cache-Control", "max-age=86400");  // la page ajoute ?t=taille à l'adresse
  serveur.setContentLength(f.size());
  serveur.send(200, typeImage(chemin), "");
  // Chacun son tour avec les connexions sécurisées (commun.h) : on attend la
  // fin de celle en cours, 3 s au plus (sinon on envoie quand même).
  bool pris = verrouReseau && xSemaphoreTake(verrouReseau, pdMS_TO_TICKS(3000)) == pdTRUE;
  struct Rendre { bool p; ~Rendre() { if (p) xSemaphoreGive(verrouReseau); } } rendre{pris};
  WiFiClient client = serveur.client();
  int fd = client.fd();
  uint32_t debut = millis(), progres = millis();
  size_t n;
  while (fd >= 0 && (n = f.read(tamponEnvoi, sizeof tamponEnvoi)) > 0) {
    size_t envoye = 0;
    while (envoye < n) {
      int r = send(fd, tamponEnvoi + envoye, n - envoye, MSG_DONTWAIT);
      if (r > 0) { envoye += r; progres = millis(); continue; }
      // Tampon plein (EAGAIN) ou mémoire réseau momentanément pleine pendant une
      // connexion sécurisée (ENOMEM, ENOBUFS) : on attend ; autre erreur : client parti.
      if (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != ENOMEM && errno != ENOBUFS) return;
      if (millis() - progres > 3000 || millis() - debut > 20000) return;  // client qui ne lit plus
      delay(2);  // tampon d'envoi plein : on laisse le réseau travailler
    }
    feedLoopWDT();
  }
}

void demarrerWeb() {
  // La page principale (onglets) est servie à la racine ; /reglages reste valable.
  // v1.12 : sur le point d'accès, la racine est la page de configuration du WiFi.
  serveur.on("/", HTTP_GET, []() {
    serveur.send_P(200, "text/html; charset=utf-8", viaPointAcces() ? PAGE_INSTALLATION : PAGE_REGLAGES);
  });
  serveur.on("/installation", HTTP_GET, []() { serveur.send_P(200, "text/html; charset=utf-8", PAGE_INSTALLATION); });
  serveur.on("/secours", HTTP_GET, pageSecours);
  serveur.on("/langue-en.json", HTTP_GET, []() {  // v1.10
    noterEtape("web dictionnaire anglais");
    serveur.send_P(200, "application/json; charset=utf-8", LANGUE_EN);
  });
  serveur.on("/images.json", HTTP_GET, []() {
    noterEtape("web liste des images");
    serveur.send(200, "application/json; charset=utf-8", jsonImages());
  });
  serveur.on("/images/envoi", HTTP_POST, finEnvoiImage, recevoirImage);
  serveur.on("/images/supprimer", HTTP_POST, []() {
    String chemin;
    if (!systemeFichiersOk || !cheminImage(serveur.arg("nom"), chemin)) { repondre(false, "nom d'image invalide"); return; }
    if (!LittleFS.exists(chemin)) { repondre(false, "image introuvable"); return; }
    bool affichee = imageAffichee == chemin;
    if (affichee) arreterImage();
    bool ok = LittleFS.remove(chemin);
    listerImages();
    if (affichee) passerEcranSuivant();
    repondre(ok, "suppression impossible");
  });
  serveur.on("/images/afficher", HTTP_POST, []() {
    String chemin;
    if (!systemeFichiersOk || !cheminImage(serveur.arg("nom"), chemin) || !LittleFS.exists(chemin)) { repondre(false, "image introuvable"); return; }
    repondre(afficherImageMaintenant(chemin), "image illisible (format non pris en charge ?)");
  });
  // Notification instantanée (v1.7) : /notifier?texte=…[&couleur=jaune][&fois=3],
  // en GET (lien enregistré sur un téléphone) ou en POST (domotique).
  auto notifier = []() {
    JsonDocument d;
    d["texte"] = serveur.hasArg("texte") ? serveur.arg("texte") : serveur.arg("t");
    char texte[MAX_CARACTERES_MESSAGE * 3 + 1];
    String erreur;
    if (!lireTexte(d["texte"], MAX_CARACTERES_MESSAGE, texte, sizeof texte, "notification", erreur)) { repondre(false, erreur); return; }
    if (!texte[0]) { repondre(false, "texte vide : /notifier?texte=Bonjour"); return; }
    int couleur = 1;  // jaune
    if (serveur.hasArg("couleur")) {
      couleur = indiceDans(serveur.arg("couleur").c_str(), NOMS_COULEURS, NB_COULEURS);
      if (couleur < 0) { repondre(false, "couleur inconnue (blanc, jaune, cyan, vert, orange, rouge, arc-en-ciel)"); return; }
    }
    int fois = serveur.hasArg("fois") ? serveur.arg("fois").toInt() : 3;
    if (fois < 1 || fois > 10) { repondre(false, "fois : entre 1 et 10"); return; }
    if (!ajouterNotification(texte, couleur, fois)) { repondre(false, "déjà 4 notifications en attente"); return; }
    notificationRecue();
    repondre(true, "", ",\"en_attente\":" + String(nbNotifications));
  };
  serveur.on("/notifier", HTTP_GET, notifier);
  serveur.on("/notifier", HTTP_POST, notifier);
  serveur.on("/afficher", HTTP_POST, []() {
    if (serveur.arg("ecran") == "pluie") { repondre(commencerAlertePluie(true), ""); return; }  // exemple d'alerte
    if (serveur.arg("ecran") == "message" && serveur.hasArg("n")) {  // v1.17 : un message précis, même hors horaires
      repondre(afficherMessageNumero(serveur.arg("n").toInt()), "message introuvable : enregistrez d'abord");
      return;
    }
    int type = indiceDans(serveur.arg("ecran").c_str(), NOMS_ECRANS, NB_TYPES_ECRAN);
    if (type < 0) { repondre(false, "écran inconnu"); return; }
    repondre(afficherEcran(type), "cet écran n'est pas dans l'ordre des écrans, ou n'a rien à montrer pour l'instant");
  });
  // « m » identique à GeekMagic : les scripts du projet reconnaissent l'appareil.
  serveur.on("/v.json", HTTP_GET, []() {
    serveur.send(200, "application/json; charset=utf-8", String("{\"m\": \"Pixel64x32\",\"v\":\"") + VERSION_FIRMWARE + "\"}");
  });
  serveur.on("/memoire.json", HTTP_GET, []() {  // v1.23 : mémoire utile, journal des manques
    noterEtape("web memoire");
    serveur.send(200, "application/json; charset=utf-8", jsonMemoire());
  });
  serveur.on("/etat.json", HTTP_GET, []() {
    noterEtape("web etat");
    serveur.send(200, "application/json; charset=utf-8", jsonEtat());
  });
  // Capture d'écran (v1.22) : la toile 64x32 telle qu'envoyée à l'écran, en BMP
  // 24 bits (6 198 octets). Envoyée ligne par ligne (192 octets) : aucune grosse
  // réservation de mémoire, même pendant une connexion sécurisée.
  serveur.on("/capture.bmp", HTTP_GET, []() {
    noterEtape("web capture");
    if (!toile) { serveur.send(503, "text/plain; charset=utf-8", "écran non initialisé"); return; }
    // v1.23 : ?t=… (ms) sur une page de bourse : cet instant de son animation,
    // composé sur la toile sans toucher à l'écran (images de la présentation).
    bool instant = serveur.hasArg("t") && (typeAffiche == ECRAN_BOURSE || typeAffiche == ECRAN_BOURSE2);
    if (instant) dessinerBourseAffichee(serveur.arg("t").toInt(), false);
    constexpr uint32_t TAILLE_LIGNE = LARGEUR * 3, TAILLE = 54 + TAILLE_LIGNE * HAUTEUR;
    uint8_t entete[54] = {'B', 'M'};
    auto ecrire32 = [&entete](int pos, uint32_t v) { for (int k = 0; k < 4; k++) entete[pos + k] = (v >> (8 * k)) & 0xFF; };
    ecrire32(2, TAILLE); ecrire32(10, 54); ecrire32(14, 40); ecrire32(18, LARGEUR);
    ecrire32(22, HAUTEUR);  // hauteur positive : lignes rangées du bas vers le haut
    entete[26] = 1; entete[28] = 24; ecrire32(34, TAILLE_LIGNE * HAUTEUR);
    serveur.setContentLength(TAILLE);
    serveur.sendHeader("Cache-Control", "no-store");
    serveur.send(200, "image/bmp", "");
    serveur.sendContent((const char *)entete, sizeof entete);
    const uint16_t *points = toile->getBuffer();
    uint8_t ligne[TAILLE_LIGNE];
    for (int y = HAUTEUR - 1; y >= 0; y--) {
      for (int x = 0; x < LARGEUR; x++) {  // RGB565 → 8 bits par couleur, ordre B, V, R du BMP
        uint16_t c = points[y * LARGEUR + x];
        uint8_t r = (c >> 11) & 0x1F, v = (c >> 5) & 0x3F, b = c & 0x1F;
        ligne[x * 3] = (b << 3) | (b >> 2);
        ligne[x * 3 + 1] = (v << 2) | (v >> 4);
        ligne[x * 3 + 2] = (r << 3) | (r >> 2);
      }
      serveur.sendContent((const char *)ligne, TAILLE_LIGNE);
    }
    if (instant) dessinerBourseAffichee(millis() - debutPage, false);  // la toile revient à l'instant présent
  });
  serveur.on("/suivant", HTTP_GET, []() {
    passerEcranSuivant();
    serveur.sendHeader("Location", "/");
    serveur.send(303);
  });
  // Essai du chien de garde (v1.9) : bloque volontairement la boucle ; l'appareil
  // doit redémarrer seul en 30 s environ et l'indiquer sur la page. Même effet
  // qu'un redémarrage, d'où l'absence de bouton.
  serveur.on("/diagnostic/bloquer", HTTP_POST, []() {
    serveur.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
    noterEtape("essai du chien de garde");
    for (;;) delay(100);
  });
  // Essai de l'enregistreur de plantage (v1.22) : écriture volontaire à une
  // adresse interdite → redémarrage, puis « plantage » dans /etat.json.
  serveur.on("/diagnostic/plantage", HTTP_POST, []() {
    serveur.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
    serveur.client().stop();
    delay(200);
    noterEtape("essai de l'enregistreur de plantage");
    *(volatile uint32_t *)0x10 = 1;
  });
  // Essai du point d'accès (v1.12) : allumé N minutes (1 à 15) SANS couper le
  // WiFi, pour vérifier avec un téléphone l'écran d'installation et la page qui
  // s'ouvre toute seule. Il s'éteint seul ensuite.
  serveur.on("/diagnostic/point-acces", HTTP_POST, []() {
    int minutes = serveur.hasArg("minutes") ? serveur.arg("minutes").toInt() : 5;
    if (minutes < 1 || minutes > 15) { repondre(false, "minutes : entre 1 et 15"); return; }
    if (!modeSecours) allumerPointAcces();
    finEssaiPointAcces = (millis() + minutes * 60000UL) | 1;
    repondre(true, "", ",\"nom\":\"" + String(nomPointAcces) + "\"");
  });
  // Essai de la surveillance du WiFi (v1.23) : l'écran quitte le WiFi de
  // lui-même (code 8, le cas où le cœur ESP32 n'essaie plus) ; il doit revenir
  // seul en 20 s environ. La box n'est pas touchée.
  serveur.on("/diagnostic/couper-wifi", HTTP_POST, []() {
    serveur.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
    serveur.client().stop();
    delay(300);
    esp_wifi_disconnect();
  });
  // Essai de la relance automatique (v1.18) : le PROCHAIN firmware installé
  // échouera volontairement une fois au démarrage (voir pixel-fr.ino).
  serveur.on("/diagnostic/echec-maj", HTTP_POST, []() {
    Preferences p;
    bool ok = p.begin("pixelfr", false) && p.putBool("simul_echec", true);
    p.end();
    repondre(ok, "enregistrement impossible");
  });
  serveur.on("/redemarrer", HTTP_GET, []() {
    serveur.send(200, "text/plain; charset=utf-8", T("Redémarrage…", "Restarting…"));
    validerSiEnAttente();  // v1.12
    delay(300);
    redemarrer();  // v1.9 : voir commun.h
  });
  // --- Réglages ---
  serveur.on("/reglages", HTTP_GET, []() { serveur.send_P(200, "text/html; charset=utf-8", PAGE_REGLAGES); });
  serveur.on("/reglages.json", HTTP_GET, []() {
    envoyerReglagesJson(false);
  });
  serveur.on("/fuseaux.json", HTTP_GET, []() {  // v1.8 : liste du menu « fuseau horaire » (v1.9 : + groupe)
    String j;
    j.reserve(NB_FUSEAUX * 110);
    j = "[";
    for (int i = 0; i < NB_FUSEAUX; i++)
      j += String(i ? "," : "") + "{\"nom\":\"" + FUSEAUX[i].nom + "\",\"libelle\":\"" + echapperJson(FUSEAUX[i].libelle) +
           "\",\"groupe\":\"" + echapperJson(FUSEAUX[i].groupe) + "\"}";
    serveur.send(200, "application/json; charset=utf-8", j + "]");
  });
  serveur.on("/reglages", HTTP_POST, []() {
    noterEtape("web enregistrement des reglages");
    JsonDocument d;
    std::unique_ptr<Reglages> copie(nouveauxReglages());  // v1.14 : sur le tas (voir reglages.h)
    String erreur;
    if (!copie) erreur = "mémoire momentanément pleine : cliquez encore sur Enregistrer";
    else if (deserializeJson(d, serveur.arg("plain"))) erreur = "données illisibles";
    else if (reglagesDepuisJson(d, reglages, *copie, erreur)) {
      const Reglages &nouveaux = *copie;
      bool fuseauChange = strcmp(nouveaux.fuseau, reglages.fuseau) != 0;
      appliquerReglages(nouveaux);
      if (fuseauChange) appliquerFuseau();  // le serveur de temps : au prochain redémarrage (voir appliquerHeure)
      if (!enregistrerReglages()) erreur = "appliqué mais pas enregistré (mémoire momentanément pleine) : cliquez encore sur Enregistrer";
      commencerSequence();
      apercuLuminosite(-1);  // fin de l'aperçu : le réglage enregistré s'applique
    }
    if (erreur.length()) {
      JsonDocument r;
      r["ok"] = false;
      r["erreur"] = erreur;
      String s;
      serializeJson(r, s);
      serveur.send(400, "application/json; charset=utf-8", s);
    } else {
      envoyerReglagesJson(true);
    }
  });
  // --- WiFi (v1.8) ---
  // Recherche des réseaux en arrière-plan : la page interroge jusqu'à « fini ».
  serveur.on("/wifi/recherche", HTTP_GET, []() {
    int n = WiFi.scanComplete();
    if (serveur.hasArg("nouvelle") && n >= 0) { WiFi.scanDelete(); n = WIFI_SCAN_FAILED; }
    if (n == WIFI_SCAN_FAILED) WiFi.scanNetworks(true, false);  // asynchrone, sans les réseaux masqués
    if (n < 0) { serveur.send(200, "application/json; charset=utf-8", "{\"etat\":\"en_cours\"}"); return; }
    String j = "{\"etat\":\"fini\",\"reseaux\":[";
    bool premier = true;
    for (int i = 0; i < n; i++) {
      String ssid = WiFi.SSID(i);
      if (!ssid.length()) continue;
      bool doublon = false;  // même nom sur plusieurs bornes : on garde le meilleur signal
      for (int k = 0; k < n && !doublon; k++) if (k != i && WiFi.SSID(k) == ssid && (WiFi.RSSI(k) > WiFi.RSSI(i) || (WiFi.RSSI(k) == WiFi.RSSI(i) && k < i))) doublon = true;
      if (doublon) continue;
      j += String(premier ? "" : ",") + "{\"ssid\":\"" + echapperJson(ssid) + "\",\"rssi\":" + String(WiFi.RSSI(i)) +
           ",\"securise\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true") +
           ",\"canal\":" + String(WiFi.channel(i)) + "}";
      premier = false;
    }
    WiFi.scanDelete();
    serveur.send(200, "application/json; charset=utf-8", j + "]}");
  });
  // Nouveau réseau : enregistré, puis redémarrage. S'il ne répond pas, l'appareil
  // revient seul au réseau d'origine (reseau.h).
  serveur.on("/wifi", HTTP_POST, []() {
    JsonDocument d;
    if (deserializeJson(d, serveur.arg("plain"))) { repondre(false, "données illisibles"); return; }
    String ssid = d["ssid"] | "", mdp = d["mdp"] | "";
    if (ssid.length() == 0 || ssid.length() > 32) { repondre(false, "nom du réseau : 1 à 32 caractères"); return; }
    if (mdp.length() != 0 && (mdp.length() < 8 || mdp.length() > 63)) { repondre(false, "mot de passe : 8 à 63 caractères (ou vide pour un réseau ouvert)"); return; }
    if (!enregistrerReseau(ssid.c_str(), mdp.c_str())) { repondre(false, "enregistrement impossible"); return; }
    repondre(true, "");
    validerSiEnAttente();  // v1.12
    delay(500);
    redemarrer();  // v1.9 : voir commun.h
  });
  serveur.on("/wifi/oublier", HTTP_POST, []() {
    oublierReseau();
    repondre(true, "");
    validerSiEnAttente();  // v1.12
    delay(500);
    redemarrer();  // v1.9 : voir commun.h
  });
  // Aperçu de luminosité (curseur de la page de réglages), non enregistré.
  serveur.on("/luminosite", HTTP_POST, []() {
    String s = serveur.arg("pct");
    bool valide = s.length() >= 1 && s.length() <= 3;
    for (size_t i = 0; i < s.length(); i++) if (!isDigit(s[i])) valide = false;
    int pct = valide ? s.toInt() : -1;
    if (pct < 0 || pct > 100) {
      serveur.send(400, "application/json; charset=utf-8", "{\"ok\":false,\"erreur\":\"pct : entre 0 et 100\"}");
      return;
    }
    apercuLuminosite(pct);
    serveur.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  });
  serveur.on("/reglages/defaut", HTTP_POST, []() {
    std::unique_ptr<Reglages> defaut(nouveauxReglages());  // v1.14 : sur le tas
    if (!defaut) { repondre(false, "mémoire momentanément pleine : réessayez"); return; }
    reglagesParDefaut(*defaut);
    appliquerReglages(*defaut);
    appliquerFuseau();
    effacerReglagesEnregistres();
    commencerSequence();
    apercuLuminosite(-1);
    envoyerReglagesJson(true);
  });

  serveur.on("/update", HTTP_POST, finMiseAJour, recevoirMiseAJour);
  serveur.onNotFound([]() {
    // v1.12 : portail captif. Le téléphone vérifie s'il a Internet en demandant
    // une page connue (generate_204, hotspot-detect.html…) : on le renvoie vers
    // la page de configuration, qu'il ouvre alors tout seul.
    if (viaPointAcces() && serveur.hostHeader() != WiFi.softAPIP().toString()) {
      serveur.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
      serveur.send(302, "text/plain", "");
      return;
    }
    // Les images elles-mêmes (vignettes de l'onglet Images) : /image/<nom>
    String uri = decoderUrl(serveur.uri()), chemin;
    if (serveur.method() == HTTP_GET && systemeFichiersOk && uri.startsWith("/image/") &&
        cheminImage(uri.substring(7), chemin)) {
      File f = LittleFS.open(chemin, "r");
      if (f && !f.isDirectory()) {
        envoyerFichierImage(f, chemin);
        f.close();
        return;
      }
      if (f) f.close();
    }
    serveur.send(404, "text/plain; charset=utf-8", "Page introuvable");
  });
  serveur.begin();
}
