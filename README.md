# pixel-fr

**Alternative firmware for the GeekMagic Pixel Display 64×32** (ESP32), with a
web settings page in **English or French**.
*Firmware alternatif pour l'écran GeekMagic Pixel Display 64×32 — [version française plus bas](#français).*

> Unofficial project, not affiliated with GeekMagic. “GeekMagic” is only used
> to name the compatible hardware.
>
> **Personal project**: questions and suggestions are welcome. I will be glad to
> help and I will answer your requests ([Issues](../../issues)).

> [!WARNING]
> This firmware was written entirely by an AI (Claude, by Anthropic), with a human
> for the ideas, the instructions and the tests on a real display. It has not been
> reviewed line by line by an experienced developer. Please read the code carefully
> before installing it, especially the firmware update (`web.h`) and the start-up
> safety checks (`pixel-fr.ino`). The display's USB port only supplies power: if a
> firmware ever stopped it from starting, repairing it would mean opening the case
> and wiring a 3.3 V USB-serial adapter. Use it at your own risk. The author declines
> all responsibility for any malfunction of the display, loss of data (settings,
> images) or any other problem. See the [licence](LICENSE) (MIT, no warranty).

> [!NOTE]
> **Beta**: tested only on a single GeekMagic Pixel Display 64×32 (ESP32-D0WD-V3
> chip, 8 MB flash, no PSRAM), in daily use since November 2026, installed over
> GeekMagic firmware 1.0.19, whose boot loader and partition table pixel-fr keeps.
> Other GeekMagic products, or other versions of the hardware or of the original
> firmware, may use a different chip, wiring, LED panel or partition table: pixel-fr
> will probably not work on them without changes. If in doubt, open an
> [Issue](../../issues) before installing.

<p align="center"><img src="docs/images/en-horloge-blocs.gif" width="512" alt="Falling blocks clock with seconds, on the 64×32 LED display"></p>
<p align="center"><b><a href="https://seb14-mod.github.io/pixel-fr/">Illustrated presentation</a></b> · <a href="#screenshots">Screenshots</a> · <a href="#whats-different-from-the-geekmagic-firmware">Differences with the GeekMagic firmware</a> · <a href="../../releases/latest">Download</a></p>

## Why this project

At first, I only wanted to **translate** the GeekMagic firmware into French.
Along the way, the ideas kept coming, and it became **a whole new firmware**,
written from scratch, with plenty of new options and ways to make the display
your own: new screens, free screen order, colours, messages, countdowns, safe
updates… and, of course, French and English.

## Features

- **Clocks**: classic, falling blocks, morphing digits, clock + weather; optional
  **seconds** (they fall in blocks too on the blocks clock); custom colours, 12/24 h.
- **Weather** (Open-Meteo): now (large animated icon), details, 3-day forecast, rain alert.
- **Stocks** (Yahoo Finance): up to 10 symbols (shares, indices, currencies, gold…),
  day/5-day/1-month/6-month/1-year chart, shown in your currency (EUR, USD, GBP, CHF,
  CAD, AUD, JPY); currency pairs with 2 decimals; a second layout over a GIF background;
  **6 animations you can combine** (slide, line by line, counter, drawn chart, beating
  arrow, shine), with adjustable speed and counter start. A **“Search on Yahoo Finance”** box on the page helps you find a symbol.
- **Images**: animated GIFs, and photos (JPG, PNG…) cropped on the page before upload.
- **Scrolling messages** (up to 6): colour, speed, **days of the week, time range,
  dates** (once or every year); symbols ☺ ♥ ♪ ☼…; live info such as `{time}`, `{date}`,
  `{temp}`, `{weather}`, `{nameday}`, or `{Countdown name}` for the days left.
- **Countdowns** (up to 8): name and countdown colours, effect speed, optional
  background image; once or every year.
- Almanac (sun, moon; French name days), instant notifications (`/notifier?texte=Hello`),
  night brightness, 60 time zones.
- **Safe updates**: a new firmware only “validates” itself once it works
  (WiFi + display, up to 3 minutes). If it crashes or fails, the display goes
  back to the previous firmware on its own. Your images are never erased.

## Screenshots

Exact captures of the display (taken from its own `/capture.bmp` address, since 1.22), drawn as LEDs.

<table>
<tr><td><img src="docs/images/en-horloge-morphing.gif" width="384" alt="Morphing clock"><br><sub>Morphing clock</sub></td>
<td><img src="docs/images/en-horloge-meteo.png" width="384" alt="Weather clock"><br><sub>Weather clock</sub></td></tr>
<tr><td><img src="docs/images/en-meteo-anime.gif" width="384" alt="Weather now"><br><sub>Weather now, animated icon</sub></td>
<td><img src="docs/images/en-meteo-3.png" width="384" alt="3-day forecast"><br><sub>3-day forecast</sub></td></tr>
<tr><td><img src="docs/images/en-bourse-anime.gif" width="384" alt="Animated stock page: Anthropic pushes Nvidia, the price rolls up and the day chart draws itself"><br><sub>Stock in your currency, animated: slide, counter, drawn chart, shine</sub></td>
<td><img src="docs/images/en-bourse2-anime.gif" width="384" alt="Animated stock page over a background image"><br><sub>Stocks over a background image: lines in a cascade, beating arrow</sub></td></tr>
<tr><td><img src="docs/images/en-message.gif" width="384" alt="Scrolling message"><br><sub>Scrolling message with live info</sub></td>
<td><img src="docs/images/en-compte-2.png" width="384" alt="Countdown over a background image"><br><sub>Countdown over a background image</sub></td></tr>
<tr><td><img src="docs/images/en-ephemeride-1.png" width="384" alt="Almanac"><br><sub>Almanac: date, week, day of the year (then sun and moon)</sub></td>
<td><img src="docs/images/en-pluie.png" width="384" alt="Rain alert"><br><sub>Rain alert within the hour</sub></td></tr>
</table>

Background image: *The Starry Night*, Vincent van Gogh (public domain).

<p align="center"><img src="docs/images/page-en-ecrans.png" width="640" alt="Settings page, Screens tab"><br><sub>The settings page (Screens tab)</sub></p>

## What's different from the GeekMagic firmware

Compared with GeekMagic's own firmware (version 1.0.19):

| | GeekMagic firmware | pixel-fr |
|---|---|---|
| Language | English only | **French or English**, page and display |
| Settings | Six pages, a “Save” button per block | One page with tabs; changes apply at once, brightness previewed live |
| Screen order | A loop of themes, one interval for all | **Free order** of up to 8 steps, a duration per screen |
| Weather | OpenWeatherMap (city code, optional API key), shown on the weather clock | **Open-Meteo, no key**: search the city by name; 3 weather pages (now, details, 3 days) with animated icons; **rain alert** within the hour |
| Stocks | Symbol and price in the market's currency | **Company name**, price **converted to your currency**, day curve with previous close, period from 1 day to 1 year, currency pairs to 2 decimals, symbol search on the page |
| Clocks | Tetris, Morphing, Weather clock | Classic, **Falling blocks** (written from scratch), Morphing, Weather clock, or alternate; **seconds** optional |
| Time zone | UTC offset, manual daylight saving switch | **60 zones by city**, daylight saving automatic |
| Extra screens | — | **Scrolling messages** (6, by day, time and date), **countdowns** (8), **almanac** (French name day, sun, moon), **notifications** by web address |
| Updates | Upload only | **Safe updates**: automatic return to the previous version if the new one fails, automatic retry, fallback page `/secours` |
| First setup | WiFi setup portal | Reuses the WiFi already set by GeekMagic; otherwise a setup network with a code shown on the display |
| Source code | Closed | **Open source** (MIT) |

Not in pixel-fr: choosing the date format (fixed: “Fri 11 Dec”) and the WiFi start-up delay (pixel-fr retries by itself instead).

## Installing (no cable needed)

1. Download `pixel-fr-<version>.bin` from the [Releases](../../releases) page.
2. Open your display's web page (GeekMagic firmware): **System → 6. Firmware update → UPLOAD**,
   choose the `.bin` file and send it.
3. The display restarts on pixel-fr (about 10 s):
   - if it was already on your WiFi, it **reconnects by itself** (it reuses the network
     saved by the GeekMagic firmware);
   - otherwise it shows **WiFi `Pixel-XXXX`** and a **password** on the display: join that
     network with your phone; the setup page opens by itself (otherwise open `http://192.168.4.1`,
     the address the display shows once your phone is connected),
     choose your home WiFi (2.4 GHz). The page address then scrolls on the display.
4. Settings: `http://<display address>/` (also shown in your router as **pixel-fr**).

If the first install ever comes back to the GeekMagic firmware on its own, just send the file again.

### Updating pixel-fr

Settings page, **System** tab → **Firmware update**: choose the new `.bin` file.
On this hardware, a new firmware sometimes fails to start the first time (a quirk
of the boot loader): since 1.18, pixel-fr notices it and **relaunches the update
by itself**, up to twice. If it still fails, the System tab shows it under
“Last error”: send the file again.
Your settings and images are kept.

### Going back to the GeekMagic firmware

Open `http://<display address>/secours` and install GeekMagic's official `.bin`
([GeekMagic's GitHub](https://github.com/GeekMagicClock/pixel64x32)). It is not
redistributed here.

## Tips

- **Screen order** (Screens tab): 8 steps at most. A message or a countdown only
  shows if “Message” or “Countdown” is in the order: free a step if it is full.
- **GIFs**: make them exactly **64 × 32 pixels** (a bigger GIF is not shrunk: only
  its centre shows). Aim for **100–150 KB** at most per file (600 KB is the upload
  limit; the display has about 3.8 MB for all images). Bright colours on black look
  best; dark greys and thin text almost disappear on LEDs.
- **Backgrounds** (stocks, countdowns) are dimmed by half: prefer bright images that
  are calm where the text goes. The GIF decoder and a secure connection do not fit
  in memory together, so since 1.23 a GIF behind the stock prices (Stocks II) stays
  **still, on its first frame**, and a countdown's animated background **pauses for
  a few seconds** while weather or stock prices update, then starts again.
- **WiFi outage** (router restarted, for example): since 1.23 the display reconnects by
  itself, with no time limit; the clock stays on meanwhile.

## Building from source

- [Arduino CLI](https://arduino.github.io/arduino-cli/) or Arduino IDE, **esp32 core 2.0.14**.
- Downloaded as a ZIP? Rename the folder `pixel-fr-main` to `pixel-fr`: Arduino needs the
  folder to have the same name as `pixel-fr.ino`.
- Board: `esp32:esp32:adafruit_feather_esp32_v2:PSRAM=disabled,DebugLevel=none`
  (the display's ESP32 has no PSRAM; 8 MB flash, GeekMagic's partition table is kept).
- Libraries: ESP32 HUB75 LED MATRIX PANEL DMA Display 3.0.12, Adafruit GFX Library 1.13.0
  (+ Adafruit BusIO), ArduinoJson 7.4.3, AnimatedGIF 2.2.0, JPEGDEC 1.8.5.
- After editing the English dictionary `langue-en.json`: `node generer-langue-en.cjs`
  (rebuilds `langue-en.h`) before compiling.
- Optional, never published: `secrets.h` (see `secrets.exemple.h`) to build with your WiFi
  already set; `config-perso.h` for your own default city and stock list.
- Memory is tight (no PSRAM, each secure connection needs about 45 KB): after a change,
  check `/etat.json` (`https` failures) and `/memoire.json` (lowest useful memory, refused
  allocations).
- Since 1.23, keep these two files, they prevent failed connections: `build_opt.h` (read by
  the esp32 core when compiling; caps the WiFi receive buffers at 12, see `memoire.h`) and
  `reserve.h` (memory block set aside at startup for secure connections and the GIF decoder).
- The esp32 core 2.0.14 has a bug: after a secure connection is closed, `WiFiClientSecure`
  calls `close(0)` and closes **file number 0** of the device, whatever it is. pixel-fr works
  around it with `ClientTls` (`donnees.h`): keep it if you change the network code.
- After a crash, `/etat.json` shows a `plantage` field (cause, address, task, call stack).
  Decode the addresses with the `.elf` file **of the same build**:
  `xtensa-esp32-elf-addr2line -pfiaC -e build/pixel-fr.ino.elf <addresses>`.

```
arduino-cli compile --fqbn esp32:esp32:adafruit_feather_esp32_v2:PSRAM=disabled,DebugLevel=none --output-dir build .
```

Source code comments are in French.

## Good to know

- **No password on the settings page or on firmware updates**: anyone on your local
  network can change them. Never expose the display to the Internet.
- Weather data: [Open-Meteo](https://open-meteo.com) (CC BY 4.0), free for **non-commercial** use.
- Stock prices come from an **unofficial** Yahoo Finance endpoint: for personal use, and it may stop working.
- Provided “as is”, without warranty (see the licence). Installing another firmware may
  affect your warranty with the seller.

## Licence

MIT, see [LICENSE](LICENSE). Third-party components and data: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

---

## Français

**Firmware alternatif pour l'écran GeekMagic Pixel Display 64×32**, avec une page de
réglages en **français ou en anglais**. Projet non officiel, sans lien avec GeekMagic.
**Projet personnel** : questions et suggestions bienvenues, j'aiderai avec plaisir et
je répondrai à vos demandes ([Issues](../../issues)).

> **⚠️ Avertissement**
>
> Ce firmware a été entièrement écrit par une IA (Claude, d'Anthropic), avec un humain
> pour les idées, les instructions et les essais sur un vrai écran. Il n'a pas été relu
> ligne par ligne par un développeur expérimenté. Veuillez lire attentivement le code
> avant de l'installer, en particulier la mise à jour du firmware (`web.h`) et les
> sécurités de démarrage (`pixel-fr.ino`). La prise USB de l'écran ne sert qu'à
> l'alimentation : si un firmware l'empêchait un jour de démarrer, il faudrait ouvrir
> le boîtier et brancher un adaptateur USB-série 3,3 V pour le réparer. Son utilisation
> se fait à vos risques et périls. L'auteur décline toute responsabilité en cas de
> dysfonctionnement de l'écran, de perte de données (réglages, images) ou de tout autre
> problème. Voir la [licence](LICENSE) (MIT, sans garantie).

> **Remarque**
>
> **Bêta** : testé uniquement sur un seul GeekMagic Pixel Display 64×32 (puce
> ESP32-D0WD-V3, 8 Mo de flash, sans PSRAM), utilisé tous les jours depuis novembre
> 2026, installé par-dessus le firmware GeekMagic 1.0.19, dont pixel-fr garde le
> programme de démarrage et la table de partitions. Les autres produits GeekMagic, ou
> une autre version du matériel ou du firmware d'origine, peuvent avoir une autre puce,
> un autre câblage, un autre panneau de LED ou une autre table de partitions : pixel-fr
> n'y fonctionnera probablement pas sans modifications. En cas de doute, ouvrez une
> [Issue](../../issues) avant d'installer.

**Pourquoi ce projet** : au départ, je voulais seulement **traduire** le firmware
GeekMagic en français. Au fil des idées, c'est devenu **un nouveau firmware**, écrit
de zéro, avec plein de nouvelles options et de personnalisations : nouveaux écrans,
ordre libre, couleurs, messages, comptes à rebours, mises à jour sûres… et bien sûr
le français et l'anglais.

**Ce qu'il fait** :
- **horloges** : classique, blocs qui tombent, morphing, horloge météo ; **secondes** en
  option (elles tombent aussi en blocs) ; couleurs, 12/24 h ;
- **météo** (Open-Meteo) : maintenant (grande icône animée), détails, 3 jours, alerte pluie ;
- **bourse** (Yahoo Finance) : 10 actions, indices ou devises, courbe, devise d'affichage
  au choix, devises à 2 décimales, présentation sur image de fond, **6 animations
  combinables** (glissement, ligne par ligne, compteur, courbe tracée, flèche qui bat,
  éclat), vitesse et départ du compteur réglables ; champ **« Chercher sur Yahoo Finance »** pour trouver le code d'une action ;
- **images** : GIF animés, photos recadrées sur la page avant l'envoi ;
- **messages défilants** (6) : couleur, vitesse, **jours, heures, dates** (une fois ou
  chaque année), symboles ☺ ♥ ♪ ☼…, infos du moment (`{heure}`, `{date}`, `{temp}`,
  `{meteo}`, `{fete}`, ou `{nom d'un compte à rebours}` pour les jours restants) ;
- **comptes à rebours** (8) : couleurs du nom et du décompte, vitesse des effets, image
  de fond au choix ;
- éphéméride (fête du jour, soleil, lune), notifications, mode nuit, 60 fuseaux horaires.

**[Présentation illustrée](https://seb14-mod.github.io/pixel-fr/)** (en français et en anglais).

### Captures d'écran

Captures exactes de l'écran (prises à sa propre adresse `/capture.bmp`, depuis la 1.22), dessinées en LED.

<table>
<tr><td><img src="docs/images/fr-horloge-blocs.gif" width="384" alt="Horloge à blocs qui tombent"><br><sub>Horloge à blocs, secondes comprises</sub></td>
<td><img src="docs/images/fr-horloge-meteo.png" width="384" alt="Horloge météo"><br><sub>Horloge météo</sub></td></tr>
<tr><td><img src="docs/images/fr-meteo-anime.gif" width="384" alt="Météo du moment"><br><sub>Météo du moment, icône animée</sub></td>
<td><img src="docs/images/fr-meteo-3.png" width="384" alt="Prévisions sur 3 jours"><br><sub>Prévisions sur 3 jours</sub></td></tr>
<tr><td><img src="docs/images/fr-bourse-anime.gif" width="384" alt="Page de bourse animée : Anthropic pousse Nvidia, le cours défile et la courbe du jour se dessine"><br><sub>Bourse animée : glissement, compteur, courbe tracée, éclat</sub></td>
<td><img src="docs/images/fr-message.gif" width="384" alt="Message défilant"><br><sub>Message défilant avec infos du moment</sub></td></tr>
<tr><td><img src="docs/images/fr-compte-2.png" width="384" alt="Compte à rebours sur image de fond"><br><sub>Compte à rebours sur image de fond</sub></td>
<td><img src="docs/images/fr-ephemeride-1.png" width="384" alt="Éphéméride : fête du jour"><br><sub>Éphéméride : fête du jour</sub></td></tr>
</table>

Image de fond : *La Nuit étoilée*, Vincent van Gogh (domaine public).

<p align="center"><img src="docs/images/page-fr-ecrans.png" width="640" alt="Page de réglages, onglet Écrans"><br><sub>La page de réglages (onglet Écrans)</sub></p>

### Différences avec le firmware GeekMagic

Par rapport au firmware d'origine de GeekMagic (version 1.0.19) :

| | Firmware GeekMagic | pixel-fr |
|---|---|---|
| Langue | Anglais seulement | **Français ou anglais**, page et écran |
| Réglages | Six pages, un bouton « Save » par bloc | Une page à onglets ; effet immédiat, luminosité essayée en direct |
| Ordre des écrans | Une boucle de thèmes, un seul intervalle | **Ordre libre** de 8 étapes au plus, une durée par écran |
| Météo | OpenWeatherMap (code de ville, clé API facultative), sur l'horloge météo | **Open-Meteo, sans clé** : ville cherchée par son nom ; 3 pages météo (maintenant, détails, 3 jours) aux icônes animées ; **alerte pluie** dans l'heure |
| Bourse | Code et cours dans la devise du marché | **Nom de la société**, cours **converti dans votre devise**, courbe du jour avec la clôture de la veille, période de 1 jour à 1 an, paires de devises à 2 décimales, recherche du code sur la page |
| Horloges | Tetris, Morphing, horloge météo | Classique, **blocs qui tombent** (écrite de zéro), morphing, horloge météo, ou en alternance ; **secondes** en option |
| Fuseau horaire | Décalage UTC, heure d'été à cocher | **60 fuseaux par ville**, heure d'été automatique |
| Écrans en plus | — | **Messages défilants** (6, selon jours, heures et dates), **comptes à rebours** (8), **éphéméride** (fête du jour, soleil, lune), **notifications** par adresse web |
| Mises à jour | Envoi du fichier | **Mises à jour sûres** : retour seul à la version précédente si la nouvelle échoue, relance automatique, page de secours `/secours` |
| Première installation | Portail de configuration WiFi | Reprend le WiFi déjà réglé par GeekMagic ; sinon réseau de configuration avec un code affiché sur l'écran |
| Code source | Fermé | **Libre** (MIT) |

Absent de pixel-fr : le choix du format de la date (fixe : « Ven 11 déc ») et le délai avant connexion au WiFi (pixel-fr réessaie de lui-même).

### Installation (sans câble)

1. Téléchargez `pixel-fr-<version>.bin` dans les [Releases](../../releases).
2. Sur la page web de l'écran (firmware GeekMagic) : **System → 6. Firmware update → UPLOAD**,
   choisissez le fichier `.bin` et envoyez-le.
3. L'écran redémarre sur pixel-fr (une dizaine de secondes) :
   - s'il était déjà sur votre WiFi, il **s'y reconnecte seul** ;
   - sinon il affiche **WiFi `Pixel-XXXX`** et un **code** : connectez votre téléphone à ce
     réseau avec ce code, la page de configuration s'ouvre d'elle-même (sinon
     `http://192.168.4.1`, adresse que l'écran affiche une fois le téléphone connecté),
     choisissez le WiFi de votre box (2,4 GHz). L'adresse de la page
     défile ensuite sur l'écran.
4. Réglages : `http://<adresse de l'écran>/` (l'écran apparaît sous le nom **pixel-fr** dans la box).

Si la première installation revient seule au firmware GeekMagic, renvoyez simplement le fichier.

**Mettre à jour pixel-fr** : page de réglages, onglet **Système** → **Mise à jour du
firmware**. Sur ce matériel, une nouvelle version ne démarre parfois pas du premier coup
(défaut du programme de démarrage) : depuis la 1.18, pixel-fr s'en aperçoit et **relance
la mise à jour tout seul**, deux fois au plus. Si cela échoue encore, l'onglet Système
l'indique à « Dernière erreur » : renvoyez le fichier. Réglages et images sont conservés.

**Revenir au firmware GeekMagic** : page `http://<adresse>/secours`, installer le `.bin`
officiel de GeekMagic (non fourni ici).

### Conseils

- **Ordre des écrans** (onglet Écrans) : 8 étapes au plus. Un message ou un compte à rebours
  ne passe que si « Message » ou « Compte à rebours » figure dans l'ordre : libérez une
  étape s'il est plein.
- **GIF** : exactement **64 × 32 pixels** (un GIF plus grand n'est pas réduit : seul son
  centre s'affiche). Visez **100 à 150 Ko** au plus par fichier (600 Ko au maximum à
  l'envoi ; environ 3,8 Mo pour toutes les images). Les couleurs vives sur fond noir rendent
  le mieux ; les gris sombres et les textes fins disparaissent presque.
- **Images de fond** (bourse, comptes à rebours) : assombries de moitié, préférez des images
  claires et calmes là où passe le texte. Le décodeur de GIF et une connexion sécurisée ne
  tiennent pas ensemble en mémoire : depuis la 1.23, un GIF derrière les cours (Bourse II)
  reste **fixe, sur sa première image**, et le fond animé d'un compte à rebours **se fige
  quelques secondes** pendant la mise à jour de la météo ou des cours, puis repart.
- **Coupure du WiFi** (box redémarrée, par exemple) : depuis la 1.23, l'écran se reconnecte
  seul, sans limite de durée ; l'heure reste affichée en attendant.

**À savoir** : pas de mot de passe sur la page de réglages (toute personne de votre réseau
local peut les changer) ; ne jamais exposer l'écran sur Internet. Météo Open-Meteo gratuite
pour un usage non commercial ; cours Yahoo par un accès non officiel, qui peut cesser de
fonctionner. Fourni « tel quel », sans garantie.

Licence MIT ([LICENSE](LICENSE)) ; composants tiers : [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
