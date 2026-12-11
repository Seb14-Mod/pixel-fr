// Enregistreur de plantage (v1.22). Quand le processeur rencontre une erreur
// fatale (lecture ou écriture à une adresse interdite, instruction invalide,
// division par zéro, abort() — qui se termine par une écriture à l'adresse 0),
// on note en mémoire RTC (conservée au redémarrage) la cause, l'adresse de
// l'instruction fautive, l'adresse visée, la tâche et la pile d'appels, PUIS on
// laisse ESP-IDF faire son travail habituel (message série, redémarrage).
// Au démarrage suivant, /etat.json l'affiche (champ « plantage »). Les adresses
// se traduisent en noms de fonctions avec xtensa-esp32-elf-addr2line et le
// fichier .elf de LA MÊME compilation (voir LISEZMOI.md).
//
// Pas d'option de compilation à ajouter : on passe par la table des
// gestionnaires d'exceptions de FreeRTOS (une par cœur), seulement pour les
// causes que le système ne gère pas déjà (gestionnaire d'origine = celui qui
// déclenche le plantage). Ne voit pas les chiens de garde ni les erreurs de
// cache (elles ne passent pas par cette table) : la cause de redémarrage, elle,
// les distingue déjà.
#pragma once
#include <xtensa/xtensa_api.h>
#include <esp_debug_helpers.h>
#include <soc/cpu.h>
#include <esp_heap_caps.h>

extern "C" void xt_unhandled_exception(void *frame);  // le plantage habituel d'ESP-IDF

static const uint32_t CLE_PLANTAGE = 0x504C4E54;  // « PLNT » : plantageRtc est valable
static const int PROFONDEUR_PLANTAGE = 12;

struct Plantage {
  uint32_t cle;
  uint32_t cause;      // EXCCAUSE (28 = lecture interdite, 29 = écriture interdite…)
  uint32_t pc;         // instruction fautive
  uint32_t adresse;    // adresse visée (EXCVADDR)
  uint32_t coeur;
  uint32_t memoire;    // mémoire libre à cet instant (0 = pas pu la lire)
  uint32_t memoireBloc;
  uint32_t nb;
  uint32_t pile[PROFONDEUR_PLANTAGE];
  char tache[16];
#ifdef DIAG_FICHIERS
  uint32_t reg[16];   // a0…a15 au moment de l'erreur
  uint32_t mem8[8];   // 8 mots à l'adresse contenue dans a8 (si c'est de la mémoire vive)
#endif
};
RTC_NOINIT_ATTR Plantage plantageRtc;
Plantage plantageVu;  // copie faite au démarrage (cle == CLE_PLANTAGE si valable)
static volatile bool dansEnregistreur[2] = {false, false};

#ifdef DIAG_FICHIERS
// Version de DIAGNOSTIC seulement (compilée avec -DDIAG_FICHIERS et l'éditeur
// de liens en --wrap=fopen,fclose,close) : journal circulaire, en mémoire RTC,
// des ouvertures et fermetures de fichiers, pour savoir QUI ferme un fichier.
struct EvtFichier { uint32_t t; uint32_t fp; int16_t fd; char op; char drapeaux; char tache[8]; };
static const int TAILLE_JOURNAL = 32;
RTC_NOINIT_ATTR EvtFichier journalFichiers[TAILLE_JOURNAL];
RTC_NOINIT_ATTR uint32_t journalPos;
// Copie figée au moment du plantage (gardée jusqu'au plantage suivant, même
// si d'autres redémarrages suivent).
RTC_NOINIT_ATTR EvtFichier journalFige[TAILLE_JOURNAL];
RTC_NOINIT_ATTR uint32_t journalFigePos, journalFigeCle;
EvtFichier journalVu[TAILLE_JOURNAL];
uint32_t journalVuPos = 0;
bool journalVuValable = false;
static void noterFichier(char op, int fd, const void *fp, char drapeaux) {
  // ESP-IDF ouvre la console (fopen) AVANT le démarrage de FreeRTOS : pas de
  // tâche courante, pcTaskGetName planterait (essai du 11/12 : appareil bloqué
  // au démarrage, débranché). Rien n'est noté avant le démarrage des tâches.
  if (xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) return;
  uint32_t i = __atomic_fetch_add(&journalPos, 1, __ATOMIC_RELAXED) % TAILLE_JOURNAL;
  EvtFichier &e = journalFichiers[i];
  e.t = millis(); e.fp = (uint32_t)fp; e.fd = fd; e.op = op; e.drapeaux = drapeaux;
  const char *n = pcTaskGetName(nullptr);
  int k = 0;
  for (; n && n[k] && k < 7; k++) e.tache[k] = n[k];
  e.tache[k] = 0;
}
extern "C" {
FILE *__real_fopen(const char *, const char *);
int __real_fclose(FILE *);
int __real_close(int);
FILE *__wrap_fopen(const char *chemin, const char *mode) {
  FILE *f = __real_fopen(chemin, mode);
  noterFichier('O', f ? f->_file : -1, f, 0);
  return f;
}
int __wrap_fclose(FILE *f) {
  noterFichier('F', f ? f->_file : -1, f, f && f->_flags ? 1 : 0);  // drapeaux 0 = déjà fermé !
  return __real_fclose(f);
}
int __wrap_close(int fd) {
  if (fd < 48) noterFichier('c', fd, nullptr, 0);  // (48 et plus : connexions réseau)
  return __real_close(fd);
}
}
#endif

static void IRAM_ATTR enregistrerPlantage(XtExcFrame *cadre) {
  int coeur = xPortGetCoreID();
  if (dansEnregistreur[coeur]) { xt_unhandled_exception(cadre); return; }  // erreur pendant l'enregistrement
  dansEnregistreur[coeur] = true;
  Plantage &p = plantageRtc;
  p.cle = 0;
  p.cause = cadre->exccause;
  p.pc = cadre->pc;
  p.adresse = cadre->excvaddr;
  p.coeur = coeur;
  p.memoire = 0;
  p.memoireBloc = 0;
#ifdef DIAG_FICHIERS
  const uint32_t *r = (const uint32_t *)&cadre->a0;
  for (int k = 0; k < 16; k++) p.reg[k] = r[k];
  for (int k = 0; k < 8; k++) p.mem8[k] = 0;
  if (cadre->a8 >= 0x3FFAE000 && cadre->a8 < 0x3FFFFFE0 && !(cadre->a8 & 3))
    for (int k = 0; k < 8; k++) p.mem8[k] = ((const uint32_t *)cadre->a8)[k];
  {  // journal des fichiers figé (copie mot à mot : rien hors de la mémoire rapide)
    const uint32_t *de = (const uint32_t *)journalFichiers;
    uint32_t *vers = (uint32_t *)journalFige;
    for (size_t k = 0; k < sizeof journalFige / 4; k++) vers[k] = de[k];
    journalFigePos = journalPos;
    journalFigeCle = CLE_PLANTAGE;
  }
#endif
  const char *nom = pcTaskGetName(nullptr);
  int i = 0;
  for (; nom && nom[i] && i < (int)sizeof p.tache - 1; i++) p.tache[i] = nom[i];
  p.tache[i] = 0;
  // Pile d'appels, comme le fait ESP-IDF pour son message série.
  esp_backtrace_frame_t f = {cadre->pc, cadre->a1, cadre->a0, cadre};
  p.nb = 0;
  p.pile[p.nb++] = esp_cpu_process_stack_pc(f.pc);
  while (p.nb < (uint32_t)PROFONDEUR_PLANTAGE && f.next_pc != 0 && esp_backtrace_get_next_frame(&f))
    p.pile[p.nb++] = esp_cpu_process_stack_pc(f.pc);
  p.cle = CLE_PLANTAGE;  // l'essentiel est noté
  // En dernier (fonctions hors mémoire rapide : si ça échoue, le reste est déjà là).
  p.memoire = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  p.memoireBloc = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  xt_unhandled_exception(cadre);
}

// À appeler une fois sur CHAQUE cœur (la table est propre à chaque cœur) :
// setup() pour le cœur 1, tacheReseau() pour le cœur 0.
void installerEnregistreurPlantage() {
  static const int CAUSES[] = {0, 2, 3, 6, 9, 12, 13, 14, 15, 20, 28, 29};
  for (int c : CAUSES) {
    xt_exc_handler avant = xt_set_exception_handler(c, enregistrerPlantage);
    // Gestionnaire déjà présent (le système gère cette cause lui-même) : on le remet.
    if (avant) xt_set_exception_handler(c, avant);
  }
}

// Au démarrage : le dernier plantage noté reste en mémoire RTC (jusqu'au
// suivant, ou une coupure de courant) : il reste lisible même si d'autres
// redémarrages ont suivi ; « explique_ce_demarrage » dit s'il est la cause
// de celui-ci.
bool plantageExpliqueDemarrage = false;
void lirePlantage(esp_reset_reason_t cause) {
  if (plantageRtc.cle == CLE_PLANTAGE) {
    plantageVu = plantageRtc;
    if (plantageVu.nb > (uint32_t)PROFONDEUR_PLANTAGE) plantageVu.nb = PROFONDEUR_PLANTAGE;
    plantageVu.tache[sizeof plantageVu.tache - 1] = 0;
    plantageExpliqueDemarrage = cause == ESP_RST_PANIC;
  }
#ifdef DIAG_FICHIERS
  if (journalFigeCle == CLE_PLANTAGE) {
    memcpy(journalVu, journalFige, sizeof journalVu);
    journalVuPos = journalFigePos;
    journalVuValable = true;
  }
  journalPos = 0;
  memset(journalFichiers, 0, sizeof journalFichiers);
#endif
}

const char *nomCausePlantage(uint32_t c) {
  switch (c) {
    case 0: return "instruction invalide";
    case 2: return "erreur de lecture d'instruction";
    case 3: return "erreur de chargement";
    case 6: return "division par zero";
    case 9: return "acces mal aligne";
    case 20: return "execution interdite";
    case 28: return "lecture interdite";
    case 29: return "ecriture interdite (ou abort)";
    default: return "autre";
  }
}

// Pour /etat.json : ",\"plantage\":{…}" ou rien.
String jsonPlantage() {
  if (plantageVu.cle != CLE_PLANTAGE) return "";
  char t[160];
  snprintf(t, sizeof t, ",\"plantage\":{\"cause\":%u,\"nom\":\"%s\",\"pc\":\"0x%08x\",\"adresse\":\"0x%08x\"",
           (unsigned)plantageVu.cause, nomCausePlantage(plantageVu.cause), (unsigned)plantageVu.pc, (unsigned)plantageVu.adresse);
  String j = t;
  snprintf(t, sizeof t, ",\"explique_ce_demarrage\":%s,\"tache\":\"%s\",\"coeur\":%u,\"memoire\":%u,\"memoire_bloc\":%u,\"pile\":\"",
           plantageExpliqueDemarrage ? "true" : "false", plantageVu.tache, (unsigned)plantageVu.coeur,
           (unsigned)plantageVu.memoire, (unsigned)plantageVu.memoireBloc);
  j += t;
  for (uint32_t i = 0; i < plantageVu.nb; i++) {
    snprintf(t, sizeof t, "%s0x%08x", i ? " " : "", (unsigned)plantageVu.pile[i]);
    j += t;
  }
  j += "\"";
#ifdef DIAG_FICHIERS
  j += ",\"registres\":\"";
  for (int k = 0; k < 16; k++) { snprintf(t, sizeof t, "%sa%d=%08x", k ? " " : "", k, (unsigned)plantageVu.reg[k]); j += t; }
  j += "\",\"memoire_a8\":\"";
  for (int k = 0; k < 8; k++) { snprintf(t, sizeof t, "%s%08x", k ? " " : "", (unsigned)plantageVu.mem8[k]); j += t; }
  j += "\"";
#endif
  j += "}";
  return j;
}

#ifdef DIAG_FICHIERS
String jsonJournalFichiers() {  // du plus ancien au plus récent
  if (!journalVuValable) return "";
  String j = ",\"journal_fichiers\":[";
  char t[96];
  uint32_t n = journalVuPos < (uint32_t)TAILLE_JOURNAL ? journalVuPos : TAILLE_JOURNAL;
  for (uint32_t k = 0; k < n; k++) {
    const EvtFichier &e = journalVu[(journalVuPos - n + k) % TAILLE_JOURNAL];
    char tache[9];
    memcpy(tache, e.tache, 8); tache[8] = 0;
    for (char *c = tache; *c; c++) if (*c == '"' || *c == '\\' || *c < 32) *c = '?';
    snprintf(t, sizeof t, "%s\"%lu %c fd=%d fp=%08x d=%d %s\"", k ? "," : "", (unsigned long)e.t, e.op ? e.op : '?',
             e.fd, (unsigned)e.fp, e.drapeaux, tache);
    j += t;
  }
  j += "]";
  return j;
}
#else
String jsonJournalFichiers() { return ""; }
#endif
