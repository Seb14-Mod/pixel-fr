# pixel-fr

**Alternative firmware for the GeekMagic Pixel Display 64×32** (ESP32), with a
web settings page in **English or French**.
*Firmware alternatif pour l'écran GeekMagic Pixel Display 64×32 — [version française plus bas](#français).*

> Unofficial project, not affiliated with GeekMagic. “GeekMagic” is only used
> to name the compatible hardware. **Beta:** tested on a single unit so far
> (in daily use since November 2026).
>
> **Personal project, shared as is**: issues and suggestions are welcome, but
> there is no guaranteed support or reply time.

## Features

- **Clocks**: classic, falling blocks, morphing digits, clock + weather; optional
  **seconds** (they fall in blocks too on the blocks clock); custom colours, 12/24 h.
- **Weather** (Open-Meteo): now (large animated icon), details, 3-day forecast, rain alert.
- **Stocks** (Yahoo Finance): up to 10 symbols (shares, indices, currencies, gold…),
  day/5-day/1-month/6-month/1-year chart, shown in your currency (EUR, USD, GBP, CHF,
  CAD, AUD, JPY); currency pairs with 2 decimals; a second layout over a GIF background.
  A **“Search on Yahoo Finance”** box on the page helps you find a symbol.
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
  are calm where the text goes.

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
- Memory is tight (no PSRAM, each secure connection needs about 45 KB in one block):
  after a change, check `/etat.json` (`https` failures, lowest free memory).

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
**Bêta** : essayé sur un seul écran pour l'instant (utilisé tous les jours depuis
novembre 2026). **Projet personnel, partagé tel quel** : questions et suggestions
bienvenues, mais sans assistance ni délai de réponse garantis.

**Ce qu'il fait** :
- **horloges** : classique, blocs qui tombent, morphing, horloge météo ; **secondes** en
  option (elles tombent aussi en blocs) ; couleurs, 12/24 h ;
- **météo** (Open-Meteo) : maintenant (grande icône animée), détails, 3 jours, alerte pluie ;
- **bourse** (Yahoo Finance) : 10 actions, indices ou devises, courbe, devise d'affichage
  au choix, devises à 2 décimales, présentation sur image de fond ; champ
  **« Chercher sur Yahoo Finance »** pour trouver le code d'une action ;
- **images** : GIF animés, photos recadrées sur la page avant l'envoi ;
- **messages défilants** (6) : couleur, vitesse, **jours, heures, dates** (une fois ou
  chaque année), symboles ☺ ♥ ♪ ☼…, infos du moment (`{heure}`, `{date}`, `{temp}`,
  `{meteo}`, `{fete}`, ou `{nom d'un compte à rebours}` pour les jours restants) ;
- **comptes à rebours** (8) : couleurs du nom et du décompte, vitesse des effets, image
  de fond au choix ;
- éphéméride (fête du jour, soleil, lune), notifications, mode nuit, 60 fuseaux horaires.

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
  claires et calmes là où passe le texte.

**À savoir** : pas de mot de passe sur la page de réglages (toute personne de votre réseau
local peut les changer) ; ne jamais exposer l'écran sur Internet. Météo Open-Meteo gratuite
pour un usage non commercial ; cours Yahoo par un accès non officiel, qui peut cesser de
fonctionner. Fourni « tel quel », sans garantie.

Licence MIT ([LICENSE](LICENSE)) ; composants tiers : [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
