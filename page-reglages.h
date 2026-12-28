// Page web principale (v1.6), servie à la racine « / » (et à /reglages) depuis
// la mémoire flash. Onglets inspirés de la page d'origine GeekMagic : Écrans,
// Horloge, Météo, Bourse, Message, Images, Réseau, Système.
// v1.9 : couleurs de la bourse, Bourse II (image de fond), cours toutes les
// 30 s, fuseaux par groupe, recadrage des photos à la main.
//  - réglages : lus sur /reglages.json, enregistrés par POST /reglages (JSON) ;
//  - images : /images.json, envoi POST /images/envoi (photos recadrées en
//    64x32 dans le navigateur), /images/supprimer, /images/afficher ;
//  - « Montrer sur l'écran » : POST /afficher?ecran=… ;
//  - état : /etat.json ; mise à jour du firmware : POST /update.
// La recherche de ville interroge directement Open-Meteo depuis le navigateur.
#pragma once

static const char PAGE_REGLAGES[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pixel Display</title>
<style>
:root{color-scheme:dark;--fond:#14161a;--carte:#1d2026;--clair:#262a32;--bord:#333944;--texte:#e8eaed;--doux:#99a0ab;--accent:#00c8ff;--ok:#35c759;--err:#ff4f43;--att:#ffb020}
*{box-sizing:border-box}[hidden]{display:none!important}body{margin:0;background:var(--fond);color:var(--texte);font:15px/1.5 system-ui,"Segoe UI",sans-serif}
header{position:sticky;top:0;z-index:2;background:#101216;border-bottom:1px solid var(--bord)}
.barre{max-width:820px;margin:0 auto;padding:10px 16px;display:flex;justify-content:space-between;align-items:center;gap:8px}
h1{margin:0;font-size:19px}h1 small{color:var(--doux);font-weight:400;font-size:13px}
nav{max-width:820px;margin:0 auto;padding:0 12px;display:flex;gap:2px;overflow-x:auto;scrollbar-width:none}
nav button{background:none;border:0;border-bottom:3px solid transparent;border-radius:0;padding:8px 12px;color:var(--doux)}
nav button.actif{color:var(--texte);border-bottom-color:var(--accent)}
main{max-width:820px;margin:0 auto;padding:16px}
section{background:var(--carte);border:1px solid var(--bord);border-radius:10px;padding:16px;margin-bottom:16px}
section[hidden]{display:none}
h2{margin:0 0 8px;font-size:17px;color:var(--accent)}.aide{color:var(--doux);font-size:13px;margin:2px 0 12px}.aide a{color:var(--accent)}
label{display:flex;flex-direction:column;gap:4px;font-size:14px;color:var(--doux)}
input,select{background:#0d0f12;color:var(--texte);border:1px solid var(--bord);border-radius:6px;padding:7px 9px;font:inherit;width:100%}
input:focus,select:focus{outline:none;border-color:var(--accent)}
input[type=color]{padding:2px;height:38px;cursor:pointer}
.ligne{display:flex;flex-wrap:wrap;gap:10px;align-items:flex-end;margin-bottom:10px}.ligne>label{flex:1 1 120px}
button,a.b{background:var(--clair);color:var(--texte);border:1px solid var(--bord);border-radius:6px;padding:8px 14px;font:inherit;cursor:pointer;text-decoration:none;white-space:nowrap}
button:hover,a.b:hover{border-color:var(--accent)}button:disabled{opacity:.5;cursor:default}
button.p{background:#0091bd;border-color:#0091bd;color:#fff;font-weight:600}
button.p.attention{background:#c77d00;border-color:var(--att)}
button.danger:hover{border-color:var(--err);color:var(--err)}
.montrer{margin-top:4px}
.actions{display:grid;grid-template-columns:repeat(auto-fit,minmax(290px,1fr));gap:8px}
.actif{display:flex;gap:8px;align-items:center}.actif input{flex:0 0 120px}
.etat{font-size:13px;color:var(--doux);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.etat.ok{color:var(--ok)}.etat.err{color:var(--err)}
.ordre{display:grid;grid-template-columns:repeat(auto-fit,minmax(105px,1fr));gap:8px}
#resultats button{display:block;width:100%;text-align:left;margin-top:6px}
label.case{flex-direction:row;align-items:center;gap:8px;color:var(--texte);margin:0 0 12px;cursor:pointer}
label.case input{width:18px;height:18px;accent-color:var(--accent)}
.compte{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-bottom:10px;padding:10px;background:#181b20;border:1px solid var(--bord);border-radius:8px}
.compte input{width:auto}.compte .nom{flex:1 1 150px}.compte input[type=date]{flex:0 0 150px}.compte input[type=time]{flex:0 0 105px}
.compte label.case{margin:0}.compte .etat{flex:0 0 100%}.compte .suppr{margin-left:auto;padding:6px 11px}
.compte .options{display:flex;flex-wrap:wrap;gap:8px;flex:0 0 100%}.compte .options label{flex:1 1 140px}
.message{display:flex;flex-wrap:wrap;gap:8px;align-items:flex-end;margin-bottom:10px;padding:10px;background:#181b20;border:1px solid var(--bord);border-radius:8px}
.message .texte{flex:1 1 200px}.message .suppr{padding:6px 11px}.message .options{display:flex;flex-wrap:wrap;gap:8px;flex:0 0 100%}
.message .options label{flex:1 1 110px}.message .etat{flex:1 1 auto}.message .alerte{flex:0 0 100%}
.jours{display:flex;gap:4px;flex:0 0 100%;flex-wrap:wrap;align-items:center}.jours span{color:var(--doux);font-size:13px;margin-right:4px}
.jours label{flex-direction:row;align-items:center;gap:0;margin:0}.jours input{display:none}
.jours b{display:inline-block;min-width:30px;text-align:center;padding:4px 0;border:1px solid var(--bord);border-radius:6px;color:var(--doux);font-weight:600;cursor:pointer}
.jours input:checked+b{background:#0091bd;border-color:#0091bd;color:#fff}
.inserer{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin:12px 0 4px}.inserer span{color:var(--doux);font-size:13px}
.inserer button{padding:4px 10px;min-width:36px}
.alerte{color:var(--err);font-size:13px}
.curseur{display:flex;align-items:center;gap:12px;margin-bottom:12px}
.curseur span{flex:0 0 40px;color:var(--doux)}
.curseur input{flex:1;background:none;border:0;padding:0;accent-color:var(--accent)}
.curseur b{flex:0 0 56px;text-align:right}
.espace{height:8px;background:#0d0f12;border:1px solid var(--bord);border-radius:4px;overflow:hidden;margin:4px 0 12px}
.espace div{height:100%;background:var(--accent)}
#listeImages{display:grid;grid-template-columns:repeat(auto-fill,minmax(170px,1fr));gap:10px}
.vignette{background:#0d0f12;border:1px solid var(--bord);border-radius:8px;padding:8px;font-size:13px}
.vignette img,#toileImage,#gifImage{display:block;width:100%;aspect-ratio:2/1;object-fit:contain;image-rendering:pixelated;background:#000;border-radius:4px}
.vignette.ignoree{opacity:.55}.vignette.ecran{border-color:var(--accent)}
.nomImg{margin-top:6px;word-break:break-all}.infoImg{color:var(--doux)}
.vignette .boutons{display:flex;gap:6px;margin-top:6px}.vignette .boutons button{flex:1;padding:5px 6px}
#apercu{max-width:360px}#toileImage,#gifImage{margin-bottom:10px}
#toileImage{cursor:grab;touch-action:none}#toileImage:active{cursor:grabbing}
.glissiere{padding:0;border:0;background:none;accent-color:var(--accent)}
.fondApercu{display:block;width:100%;max-width:256px;aspect-ratio:2/1;object-fit:contain;image-rendering:pixelated;background:#000;border-radius:4px;margin:0 0 10px}
table.etats{border-collapse:collapse;width:100%}table.etats td{padding:4px 0;border-bottom:1px solid var(--bord);vertical-align:top}
table.etats td:first-child{color:var(--doux);width:42%}
#notif{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:var(--ok);color:#06210e;font-weight:600;padding:10px 18px;border-radius:8px;opacity:0;transition:opacity .2s;pointer-events:none;max-width:90vw;text-align:center;z-index:3}
#notif.v{opacity:1}#notif.e{background:var(--err);color:#fff}
</style></head><body>
<header><div class="barre"><h1>Pixel Display <small id="version"></small></h1>
<select id="langue" title="Langue / Language" style="width:auto;margin-left:auto"><option value="fr">FR</option><option value="en">EN</option></select>
<button class="p" id="enregistrer">Enregistrer</button></div>
<nav id="onglets"><button data-o="ecrans">Écrans</button><button data-o="horloge">Horloge</button><button data-o="meteo">Météo</button>
<button data-o="bourse">Bourse</button><button data-o="message">Message</button><button data-o="images">Images</button><button data-o="reseau">Réseau</button><button data-o="systeme">Système</button></nav></header>
<main>

<!-- ═══ Écrans ═══ -->
<section data-o="ecrans"><h2>Ordre des écrans</h2>
<p class="aide">Jusqu'à 8 étapes, jouées en boucle dans l'ordre ; « — » = étape ignorée. Un écran sans rien à montrer est sauté.</p>
<div class="ordre" id="ordre"></div></section>
<section data-o="ecrans"><h2>Durées</h2>
<div class="ligne">
<label>Horloge (s)<input type="number" id="dHorloge" min="2" max="300"></label>
<label>Page météo (s)<input type="number" id="dMeteo" min="2" max="300"></label>
<label>Page bourse, I et II (s)<input type="number" id="dBourse" min="2" max="300"></label>
</div><div class="ligne">
<label>Image (s)<input type="number" id="dImage" min="2" max="300"></label>
<label>Images par passage<input type="number" id="nImages" min="1" max="30"></label>
<label>Compte à rebours (s)<input type="number" id="dCompte" min="2" max="300"></label>
<label>Éphéméride (s par page)<input type="number" id="dEphem" min="2" max="300"></label>
</div></section>
<section data-o="ecrans"><h2>Éphéméride</h2>
<p class="aide">Deux pages : le jour et la <b>fête du jour</b> (« Bonne fête Cécile »), puis le lever et le coucher du soleil,
la durée du jour et la <b>phase de la lune</b>. À ajouter dans l'ordre des écrans ci-dessus (« Éphéméride »).</p>
<button class="montrer" data-ecran="ephemeride">Montrer sur l'écran</button></section>

<!-- ═══ Horloge ═══ -->
<section data-o="horloge"><h2>Style de l'horloge</h2>
<div class="ligne"><label>Style<select id="hStyle">
<option value="alterner">Alterner les quatre (un style différent à chaque passage)</option>
<option value="classique">Classique</option><option value="blocs">Blocs qui tombent</option>
<option value="morphing">Morphing (avec les secondes)</option>
<option value="meteo">Horloge météo (l'heure, la météo et la date)</option></select></label></div>
<button class="montrer" data-ecran="horloge">Montrer sur l'écran</button></section>
<section data-o="horloge"><h2>Couleurs</h2>
<p class="aide">Pour tous les styles. Les secondes : barre du bas (classique, blocs, météo) ou chiffres des secondes (morphing).</p>
<div class="ligne">
<label>Heures<input type="color" id="cChiffres"></label>
<label>Deux-points<input type="color" id="cDeuxPoints"></label>
<label>Minutes<input type="color" id="cMinutes"></label>
<label>Secondes<input type="color" id="cSecondes"></label>
<label>Date<input type="color" id="cDate"></label>
</div>
<button id="couleursOrigine">Couleurs d'origine</button></section>
<section data-o="horloge"><h2>Heure</h2>
<div class="ligne"><label>Fuseau horaire<select id="fuseau"></select></label></div>
<p class="aide">L'heure d'été est automatique, selon les règles de chaque pays. Tous les décalages existent, de UTC−12 à UTC+14,
demi-heures et quarts d'heure compris. La météo (lever, coucher du soleil) suit aussi ce fuseau.</p>
<label class="case"><input type="checkbox" id="f12h"> Format 12 heures (« 9:05 » suivi d'un petit A le matin, P l'après-midi)</label>
<label class="case"><input type="checkbox" id="secondes"> Afficher les secondes en chiffres, en petit à droite de l'heure (horloges classique, météo et blocs ; le morphing les montre toujours)</label>
<div class="ligne"><label>Serveur de temps (NTP)<input id="ntp" placeholder="pool.ntp.org"></label></div>
<p class="aide">Inutile de le changer dans la plupart des cas : deux serveurs publics servent aussi de renfort.
Un changement de serveur est pris en compte au <b>prochain redémarrage</b> (onglet Système) ; le fuseau, lui, tout de suite.</p></section>
<section data-o="horloge"><h2>Horloge « blocs qui tombent »</h2>
<label class="case"><input type="checkbox" id="bMulti"> Blocs de toutes les couleurs (sinon : couleur des heures et minutes)</label>
<div class="ligne"><label>Vitesse des blocs<select id="bVitesse"><option value="lente">Lente</option>
<option value="normale" selected>Normale</option><option value="rapide">Rapide</option></select></label></div></section>

<!-- ═══ Météo ═══ -->
<section data-o="meteo"><h2>Ville de la météo</h2>
<div class="ligne"><label>Rechercher une ville<input id="recherche" placeholder="ex. Paris"></label><button id="chercher">Chercher</button></div>
<div id="resultats"></div>
<div class="ligne"><label>Nom<input id="villeNom"></label><label>Latitude<input id="lat"></label><label>Longitude<input id="lon"></label></div>
<button class="montrer" data-ecran="meteo">Montrer sur l'écran</button></section>
<section data-o="meteo"><h2>Unités et actualisation</h2>
<div class="ligne">
<label>Température<select id="uTemp"><option value="C">°C (Celsius)</option><option value="F">°F (Fahrenheit)</option></select></label>
<label>Vent<select id="uVent"><option value="km/h">km/h</option><option value="m/s">m/s</option><option value="mph">mph (miles/h)</option></select></label>
<label>Pression<select id="uPression"><option value="masquee">Non affichée (lever et coucher du soleil à la place)</option>
<option value="hPa">hPa</option><option value="mmHg">mmHg</option><option value="inHg">inHg</option><option value="kPa">kPa</option></select></label>
<label>Actualiser toutes les (min)<input type="number" id="mMeteo" min="5" max="180"></label>
</div><p class="aide">Données Open-Meteo (gratuites, sans clé).</p></section>
<section data-o="meteo"><h2>Alerte pluie</h2>
<label class="case"><input type="checkbox" id="alertePluie"> Prévenir quand la pluie arrive dans l'heure</label>
<p class="aide">Quand il ne pleut pas encore mais que la pluie est prévue dans l'heure, l'écran affiche
« Pluie dans 20 min » (faible, modérée ou forte) entre deux écrans, au plus toutes les 2 minutes.
Prévision par quart d'heure d'Open-Meteo, actualisée avec la météo.</p>
<div id="etatPluie" class="aide"></div>
<button class="montrer" data-ecran="pluie">Voir un exemple sur l'écran</button></section>

<!-- ═══ Bourse ═══ -->
<section data-o="bourse"><h2>Actions et actifs</h2>
<p class="aide">Codes Yahoo Finance, 10 au maximum. <b>Tout est converti automatiquement dans la devise choisie</b> :
les codes américains (TSLA, AAPL…) comme européens (MC.PA…) conviennent. Taux de change (…=X) et indices (^…) restent tels quels.
Après « Enregistrer », chaque code est vérifié : nom et cours en vert, ou « introuvable » en rouge.</p>
<div class="ligne"><label>Devise d'affichage<select id="devise"><option value="EUR">Euro (€)</option><option value="USD">Dollar américain ($)</option>
<option value="GBP">Livre sterling (£)</option><option value="CHF">Franc suisse (CHF)</option><option value="CAD">Dollar canadien (C$)</option>
<option value="AUD">Dollar australien (A$)</option><option value="JPY">Yen (¥)</option></select></label></div>
<p class="aide">Indépendante de la langue. Un cours coté dans une autre devise est converti au taux du moment (signe ≈ devant le prix).</p>
<label class="case"><input type="checkbox" id="graphique"> Afficher la courbe sous chaque cours</label>
<div class="ligne"><label>Période de la courbe et de la variation<select id="periode"><option value="jour">La journée</option>
<option value="5jours">5 jours</option><option value="mois">1 mois</option><option value="6mois">6 mois</option><option value="an">1 an</option></select></label></div>
<p class="aide">Hors « la journée », la variation affichée est celle de la période, précédée de 5J, 1M, 6M ou 1A ;
les pointillés marquent le cours au début de la période.</p>
<datalist id="catalogue">
<option value="TSLA" label="Tesla (bourse américaine)"><option value="AAPL" label="Apple (bourse américaine)">
<option value="MSFT" label="Microsoft (bourse américaine)"><option value="NVDA" label="Nvidia (bourse américaine)">
<option value="AMZN" label="Amazon (bourse américaine)"><option value="GOOGL" label="Alphabet (bourse américaine)">
<option value="META" label="Meta (bourse américaine)"><option value="ORCL" label="Oracle (bourse américaine)">
<option value="SPCX" label="SpaceX (bourse américaine)"><option value="NBIS" label="Nebius (bourse américaine)">
<option value="MC.PA" label="LVMH"><option value="OR.PA" label="L'Oréal"><option value="TTE.PA" label="TotalEnergies">
<option value="SAN.PA" label="Sanofi"><option value="AIR.PA" label="Airbus"><option value="AI.PA" label="Air Liquide">
<option value="SU.PA" label="Schneider Electric"><option value="BNP.PA" label="BNP Paribas"><option value="DG.PA" label="Vinci">
<option value="RMS.PA" label="Hermès"><option value="KER.PA" label="Kering"><option value="EL.PA" label="EssilorLuxottica">
<option value="CAP.PA" label="Capgemini"><option value="ORA.PA" label="Orange"><option value="ENGI.PA" label="Engie">
<option value="GLE.PA" label="Société Générale"><option value="ACA.PA" label="Crédit Agricole"><option value="CA.PA" label="Carrefour">
<option value="RNO.PA" label="Renault"><option value="ML.PA" label="Michelin"><option value="SGO.PA" label="Saint-Gobain">
<option value="DSY.PA" label="Dassault Systèmes"><option value="STLAP.PA" label="Stellantis">
<option value="ESE.PA" label="ETF S&amp;P 500 (Paris)"><option value="CW8.PA" label="ETF MSCI World (Paris)">
<option value="^FCHI" label="Indice CAC 40"><option value="^STOXX50E" label="Indice Euro Stoxx 50">
<option value="^GSPC" label="Indice S&amp;P 500"><option value="^IXIC" label="Indice Nasdaq">
<option value="BTC-EUR" label="Bitcoin"><option value="ETH-EUR" label="Ethereum"><option value="SOL-EUR" label="Solana">
<option value="GC=F" label="Or (coté en dollars)"><option value="SI=F" label="Argent (coté en dollars)">
<option value="BZ=F" label="Pétrole Brent (coté en dollars)"><option value="EURUSD=X" label="Euro → dollar">
</datalist>
<div class="ligne"><label>Trouver le code d'une action, d'un indice ou d'une devise<input id="rechercheAction" placeholder="ex. Airbus, Tesla, CAC 40, bitcoin"></label>
<button id="chercherAction">Chercher sur Yahoo Finance</button></div>
<p class="aide">Ouvre la recherche de <a href="https://fr.finance.yahoo.com/" target="_blank" rel="noopener" id="lienYahoo">Yahoo Finance</a>
dans un nouvel onglet. Le code est dans la colonne « Symbole » : par exemple AIR.PA pour Airbus à Paris (.PA = Paris, .DE = Francfort,
sans suffixe = bourse américaine). Recopiez-le dans une case ci-dessous, puis « Enregistrer ».</p>
<div class="actions" id="actions"></div>
<div class="ligne" style="margin-top:12px"><label>Actualiser les cours<select id="mBourse">
<option value="30">toutes les 30 secondes</option><option value="60">toutes les minutes</option><option value="120">toutes les 2 minutes</option>
<option value="300">toutes les 5 minutes</option><option value="600">toutes les 10 minutes</option><option value="900">toutes les 15 minutes</option>
<option value="1800">toutes les 30 minutes</option><option value="3600">toutes les heures</option></select></label></div>
<p class="aide">Plus c'est souvent, plus l'appareil interroge Yahoo : si des cours deviennent « introuvables », espacez un peu.</p>
<button class="montrer" data-ecran="bourse">Montrer sur l'écran</button></section>
<section data-o="bourse"><h2>Couleurs</h2>
<div class="ligne"><label>Nom de la société<input type="color" id="bCNom"></label><label>Prix<input type="color" id="bCPrix"></label></div>
<p class="aide">Pour la Bourse et la Bourse II. La variation reste en vert (hausse) ou en rouge (baisse).</p>
<button id="bCOrigine">Couleurs d'origine</button></section>
<section data-o="bourse"><h2>Animations</h2>
<label class="case"><input type="checkbox" data-anim="glissement"> Glissement : l'action suivante pousse la précédente</label>
<label class="case"><input type="checkbox" data-anim="lignes"> Ligne par ligne : nom, cours, puis variation</label>
<label class="case"><input type="checkbox" data-anim="compteur"> Compteur : le cours défile jusqu'à sa valeur</label>
<label class="case"><input type="checkbox" data-anim="courbe"> Courbe tracée : elle se dessine de gauche à droite</label>
<label class="case"><input type="checkbox" data-anim="fleche"> Flèche qui bat : ▲ monte, ▼ descend</label>
<label class="case"><input type="checkbox" data-anim="eclat"> Éclat : un reflet passe sur le cours</label>
<div class="ligne"><label>Vitesse des animations<select id="vAnim"><option value="tres_lente">Très lente</option><option value="lente">Lente</option>
<option value="normale" selected>Normale</option><option value="rapide">Rapide</option></select></label></div>
<div class="ligne"><label>Départ du compteur<select id="dCompteur"><option value="0" selected>0 % (depuis zéro)</option><option value="50">50 % du cours</option>
<option value="80">80 % du cours</option><option value="90">90 % du cours</option><option value="95">95 % du cours</option></select></label></div>
<p class="aide">Pour la Bourse et la Bourse II ; elles se combinent (glissement et ligne par ligne ensemble : en cascade).
La flèche n'existe que sans courbe, la courbe tracée qu'avec.</p>
<button class="montrer" data-ecran="bourse">Montrer sur l'écran</button></section>
<section data-o="bourse"><h2>Bourse II : les cours sur une image</h2>
<p class="aide">Les mêmes cours, en grand et sans courbe, écrits sur une de vos images : l'image est assombrie et le texte
cerné de noir pour rester lisible ; un GIF y reste fixe, sur sa première image (la mémoire ne suffit pas pour l'animer
en chargeant les cours). Quand vous choisissez une image, « Bourse II » est ajoutée
à l'ordre des écrans à l'enregistrement (s'il reste une étape libre). Pour ajouter une image : onglet Images.</p>
<div class="ligne"><label>Image de fond<select id="bFond"></select></label></div>
<img id="bFondApercu" class="fondApercu" alt="" hidden>
<button class="montrer" data-ecran="bourse2">Montrer sur l'écran</button></section>

<!-- ═══ Message ═══ -->
<section data-o="message"><h2>Messages défilants</h2>
<p class="aide">Jusqu'à 6 messages de 120 caractères, en grandes lettres (5 visibles à la fois), chacun avec sa couleur, sa vitesse
et, si besoin, ses horaires : jours de la semaine, heures, période. Un message ne passe que lorsqu'il est d'actualité ;
sans horaires, il passe tout le temps. À l'enregistrement, l'écran « Message » est ajouté à l'ordre des écrans s'il n'y est pas.</p>
<div id="messages"></div>
<button id="ajouterMessage">+ Ajouter un message</button>
<div class="inserer" id="inserer"><span>Insérer dans le message :</span></div>
<p class="aide"><b>Infos du moment</b> : écrites entre accolades, l'écran les remplace quand le message passe.
{heure} → 14h05 · {date} → lundi 8 décembre · {jour} → lundi · {temp} → 6° · {meteo} → pluie · {fete} → fête du jour ·
{Noël} (le nom d'un de vos comptes à rebours) → jours restants, par exemple « Plus que {Noël} jours ! ».</p></section>
<section data-o="message"><h2>Comptes à rebours</h2>
<p class="aide">Jusqu'à 8 : un nom (10 caractères tiennent sur l'écran, au-delà il défile), une date et,
si besoin, une heure. « Tous les ans » : repart l'année suivante (anniversaire, Noël…).
Le jour J, l'écran fait la fête jusqu'à minuit. La vitesse règle les effets : arc-en-ciel, étincelles du jour J, nom qui défile.
Sur une image de fond, l'image est assombrie et le texte entouré de noir.</p>
<div id="comptes"></div>
<button id="ajouterCompte">+ Ajouter un compte à rebours</button>
<button class="montrer" data-ecran="compte">Montrer sur l'écran</button></section>

<section data-o="message" data-sauve="non"><h2>Notification instantanée</h2>
<p class="aide">Le texte s'affiche <b>tout de suite</b>, en grand, dans un cadre qui clignote, puis l'écran reprend son cours.
Le bouton de l'appareil la fait disparaître. Rien n'est enregistré.</p>
<label>Texte<input id="nTexte" maxlength="120" placeholder="ex. À table !"></label>
<div class="alerte" id="nAlerte"></div>
<div class="ligne" style="margin-top:10px">
<label>Couleur<select id="nCouleur"><option value="jaune">Jaune</option><option value="arc-en-ciel">Arc-en-ciel</option>
<option value="blanc">Blanc</option><option value="cyan">Cyan</option><option value="vert">Vert</option>
<option value="orange">Orange</option><option value="rouge">Rouge</option></select></label>
<label>Passages<input type="number" id="nFois" min="1" max="10" value="3"></label>
<button class="p" id="nEnvoyer">Envoyer à l'écran</button></div>
<p class="aide"><b>Depuis un téléphone ou un ordinateur</b>, ce lien affiche le message (à garder en favori,
ou dans un raccourci) :</p>
<div class="ligne"><input id="nLien" readonly><button id="nCopier">Copier</button></div></section>

<!-- ═══ Images ═══ -->
<section data-o="images" data-sauve="non"><h2>Envoyer une image</h2>
<p class="aide"><b>Photos</b> (JPG, PNG, BMP…) : recadrées ici en 64x32 avant l'envoi (déplacer, zoomer, faire pivoter).
<b>GIF animés</b> : envoyés tels quels ; ils doivent faire 64x32 pixels, sinon l'écran n'en montre que le centre
(<a href="https://ezgif.com/resize" target="_blank" rel="noopener">redimensionner un GIF en ligne</a>).
Enregistrées tout de suite sur l'appareil, sans le bouton « Enregistrer ».</p>
<input type="file" id="fichierImage" accept="image/*">
<div id="apercu" hidden style="margin-top:12px">
<canvas id="toileImage" width="64" height="32"></canvas><img id="gifImage" alt="" hidden>
<div id="cadrage">
<p class="aide">Faites <b>glisser</b> l'image pour la déplacer ; <b>molette</b>, pincement à deux doigts ou curseur pour zoomer.</p>
<div class="ligne"><label>Zoom<input type="range" id="zoomCadrage" min="0" max="1000" value="0" class="glissiere"></label>
<button id="pivoter" title="Faire pivoter d'un quart de tour">↻ Pivoter</button><button id="cadreRemplir">Remplir l'écran</button>
<button id="cadreEntier">Image entière</button></div></div>
<div class="ligne"><label>Nom sur l'appareil<input id="nomImage" maxlength="40"></label><button class="p" id="envoyerImage">Envoyer</button></div>
<div class="aide" id="infoEnvoi"></div></div></section>
<section data-o="images" data-sauve="non"><h2>Images de l'appareil</h2>
<div class="aide" id="espaceTexte">…</div><div class="espace"><div id="espaceBarre" style="width:0"></div></div>
<div id="listeImages"></div></section>

<!-- ═══ Réseau ═══ -->
<section data-o="reseau" data-sauve="non"><h2>WiFi actuel</h2>
<table class="etats" id="etatWifi"></table>
<div class="alerte" id="echecWifi"></div>
<button id="oublierWifi" class="danger" hidden style="margin-top:10px">Revenir au réseau d'origine</button></section>
<section data-o="reseau" data-sauve="non"><h2>Changer de réseau</h2>
<p class="aide">WiFi <b>2,4 GHz</b> uniquement (le 5 GHz n'est pas pris en charge). Après « Enregistrer et redémarrer », l'écran
se connecte au nouveau réseau. <b>S'il n'y arrive pas</b> (mauvais mot de passe…), il revient seul au réseau actuel au bout
d'environ 20 s. Si le nouveau réseau est celui d'une autre box, l'adresse de l'écran changera : retrouvez-la dans la box.</p>
<button id="chercherWifi">Rechercher les réseaux</button>
<div id="listeWifi" style="margin-top:10px"></div>
<div class="ligne" style="margin-top:10px">
<label>Nom du réseau (SSID)<input id="wSsid" maxlength="32" placeholder="ou saisissez un réseau masqué"></label>
<label>Mot de passe<input type="password" id="wMdp" maxlength="63" autocomplete="new-password"></label></div>
<label class="case"><input type="checkbox" id="wVoir"> Afficher le mot de passe</label>
<button class="p" id="wEnregistrer">Enregistrer et redémarrer</button>
<div class="aide" id="infoWifi"></div></section>

<!-- ═══ Système ═══ -->
<section data-o="systeme"><h2>Luminosité</h2>
<p class="aide">Faites glisser le curseur en regardant l'écran : il change <b>tout de suite</b>
(aperçu de 20 s), puis « Enregistrer » pour garder le réglage. Chaque cran se voit.</p>
<div class="curseur"><span>Jour</span><input type="range" id="lJour" min="1" max="16"><b id="vJour"></b></div>
<div class="curseur"><span>Nuit</span><input type="range" id="lNuit" min="0" max="16"><b id="vNuit"></b></div>
<label class="case"><input type="checkbox" id="modeNuit"> Mode nuit : luminosité de nuit entre les heures ci-dessous</label>
<div class="ligne">
<label>Nuit de (h)<input type="number" id="nDebut" min="0" max="23"></label>
<label>jusqu'à (h)<input type="number" id="nFin" min="0" max="23"></label></div>
<p class="aide"><span id="modeLum"></span>Sur l'appareil : appui long sur le bouton pour éteindre ou rallumer l'écran ; appui court = écran suivant.</p></section>
<section data-o="systeme" data-sauve="non"><h2>État de l'appareil</h2>
<table class="etats" id="etats"></table>
<div class="ligne" style="margin-top:12px"><button id="redemarrer">Redémarrer</button><button id="defaut" class="danger">Revenir aux valeurs par défaut</button></div>
<p class="aide">Les valeurs par défaut n'effacent ni les images ni le WiFi.</p></section>
<section data-o="systeme" data-sauve="non"><h2>Mise à jour du firmware</h2>
<p class="aide">Fichier <b>.bin</b>. En cas de problème, l'appareil revient seul à la version actuelle.
Page de secours, toujours disponible : <a href="/secours">/secours</a>.</p>
<div class="ligne"><label>Fichier<input type="file" id="fichierFw" accept=".bin"></label><button id="installerFw">Installer</button></div>
<div class="aide" id="infoFw"></div></section>
<section data-o="systeme" data-sauve="non"><h2>À propos</h2>
<p class="aide"><b>pixel-fr</b>, firmware libre (licence MIT) pour le GeekMagic Pixel Display 64x32, créé par <a href="https://github.com/Seb14-Mod" target="_blank" rel="noopener">Seb14-Mod</a>. Projet non officiel, sans lien avec GeekMagic.</p>
<p class="aide">Nouvelles versions, mode d'emploi et code source : <a href="https://github.com/Seb14-Mod/pixel-fr" target="_blank" rel="noopener">github.com/Seb14-Mod/pixel-fr</a></p>
<p class="aide">Météo : <a href="https://open-meteo.com" target="_blank" rel="noopener">Open-Meteo</a> (CC BY 4.0). Cours de bourse : Yahoo Finance (accès non officiel).</p></section>
</main>
<div id="notif"></div>
<script>
const $=id=>document.getElementById(id);
// v1.22 : l'appareil ne garde que 4 connexions en attente (WiFiServer) et le navigateur en
// ouvre jusqu'à 6 au chargement : des lectures échouaient (réglages non lus, image de fond
// dite « introuvable »). Les lectures de l'appareil (GET) passent donc une par une, avec
// deux nouvelles tentatives et 15 s au plus chacune. Les envois (POST) ne sont pas touchés.
const fetchNatif=window.fetch.bind(window);let fileLectures=Promise.resolve();
window.fetch=(url,o={})=>{
  if((o.method&&o.method!=='GET')||/^https?:/i.test(String(url)))return fetchNatif(url,o);
  const p=fileLectures.then(async()=>{for(let i=0;;i++){
    try{return await fetchNatif(url,!o.signal&&window.AbortSignal&&AbortSignal.timeout?{...o,signal:AbortSignal.timeout(15000)}:o)}
    catch(e){if(i>=2)throw e;await new Promise(r=>setTimeout(r,800*(i+1)))}}});
  fileLectures=p.catch(()=>{});return p};
let REGLAGES_LUS=false;  // v1.22 : pas d'enregistrement tant que les réglages n'ont pas été lus
const REGLAGES_NON_LUS='Réglages non lus : rechargez la page avant d’enregistrer · Settings not loaded: reload the page before saving';
// ─── Langue (v1.10). La page est écrite en français ; en anglais, elle charge
// un dictionnaire (/langue-en.json, clé = texte français) et traduit tout ce
// qu'elle affiche, y compris ce qui est ajouté ensuite (observateur). Textes
// variables : f('Photo de {0}x{1}…', l, h). Messages de l'appareil : trErr(). ───
let LANGUE='fr',DICO={},LOC='fr-FR';
const norm=s=>s.replace(/\s+/g,' ').trim();
const bords=s=>s.match(/^(\s*)[\s\S]*?(\s*)$/);  // espaces de début et de fin, gardés tels quels
const t=s=>{if(LANGUE!=='en'||!s)return s;const v=DICO[norm(s)];if(!v)return s;const m=bords(s);return m[1]+v+m[2]};
const f=(m,...a)=>t(m).replace(/\{(\d)\}/g,(_,i)=>a[i]);
function tradAttr(n){for(const a of['placeholder','title','label']){const v=n.getAttribute(a);if(v){const k=norm(v);if(DICO[k]&&DICO[k]!==v)n.setAttribute(a,DICO[k])}}}
function trad(n){
  if(LANGUE!=='en'||!n)return;
  if(n.nodeType===3){const k=norm(n.nodeValue),v=k&&DICO[k];if(v&&v!==k){const m=bords(n.nodeValue);n.nodeValue=m[1]+v+m[2]}return}
  if(n.nodeType!==1||n.tagName==='SCRIPT'||n.tagName==='STYLE')return;
  tradAttr(n);
  if(n.tagName==='P'&&n.children.length){const k=norm(n.innerHTML);if(DICO[k]){n.innerHTML=DICO[k];return}}
  n.childNodes.forEach(trad)}
// Messages d'erreur de l'appareil, en français : « durée horloge : entre 2 et 300 »…
const RAISONS=[[/^entre (-?\d+) et (-?\d+)$/,'between $1 and $2'],[/^(\d+) caractères au maximum$/,'$1 characters at most'],[/^année entre (\d+) et (\d+)$/,'year between $1 and $2']];
function trErr(m){if(LANGUE!=='en'||!m)return m;if(DICO[m])return DICO[m];
  const i=m.indexOf(' : ');if(i<0)return m;
  let a=m.slice(0,i),b=m.slice(i+3);a=DICO[a]||a.replace(/^compte à rebours n°(\d)/,'countdown no. $1').replace(', nom',', name')
    .replace(', couleur du nom',', name colour').replace(', couleur du décompte',', countdown colour').replace(', vitesse',', speed').replace(', image de fond',', background image')
    .replace(/^message n°(\d)/,'message no. $1').replace(', couleur',', colour');  // v1.17
  if(DICO[b])b=DICO[b];else for(const[r,s]of RAISONS)if(r.test(b)){b=b.replace(r,s);break}
  return a+': '+b}
async function appliquerLangue(l){
  LANGUE=l==='en'?'en':'fr';LOC=LANGUE==='en'?'en-GB':'fr-FR';document.documentElement.lang=LANGUE;$('langue').value=LANGUE;
  if(LANGUE!=='en')return;
  try{DICO=await(await fetch('/langue-en.json')).json()}catch(e){DICO={}}
  trad(document.body);
  new MutationObserver(l=>l.forEach(m=>m.type==='characterData'?trad(m.target):m.type==='attributes'?tradAttr(m.target):m.addedNodes.forEach(trad)))
    .observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:['placeholder','title','label']})}
const ko=n=>Math.round(n/1024).toLocaleString(LOC)+' '+t('Ko');
const ECRANS=[['','—'],['horloge','Horloge'],['meteo','Météo'],['bourse','Bourse'],['bourse2','Bourse II (sur image)'],['images','Images'],['message','Message'],['compte','Compte à rebours'],['ephemeride','Éphéméride']];
const COULEURS_ORIGINE={chiffres:'#00c8ff',minutes:'#00c8ff',deuxPoints:'#00c8ff',secondes:'#3c78ff',date:'#ffffff'};
const COULEURS_BOURSE={nom:'#ffc800',prix:'#ffffff'};
let fondEnregistre='';
// Caractères affichables en plus de l'ASCII : même liste que versCp437() dans texte.h.
const SPECIAUX='éèêëàâçîïôûùüÉÇ°·≈↑↓→▲▼€äöÄÖÜñÑ«»£¥  ‘’“”–—ÀÂÈÊËÎÏÔÙÛ☺☻♥♦♣♠♪♫☼❤️';  // v1.17 : + symboles
const illisibles=t=>[...new Set([...t].filter(c=>!(c>=' '&&c<='~')&&!SPECIAUX.includes(c)))].join(' ');
function alerteTexte(s){const x=illisibles(s);return x?f('Ne s’afficheront pas (remplacés par « ? ») : {0}',x):''}
function notifier(t,e){const n=$('notif');n.textContent=t;n.className=e?'v e':'v';clearTimeout(notifier.m);notifier.m=setTimeout(()=>n.className='',3500)}

// ─── Onglets ───
let onglet='ecrans';
function ouvrir(o){
  if(![...document.querySelectorAll('#onglets button')].some(b=>b.dataset.o===o))o='ecrans';
  onglet=o;
  document.querySelectorAll('#onglets button').forEach(b=>b.classList.toggle('actif',b.dataset.o===o));
  document.querySelectorAll('main section').forEach(s=>s.hidden=s.dataset.o!==o);
  history.replaceState(null,'','#'+o);
  if(o==='images')chargerImages();
  if(o==='message')chargerNomsImages().then(()=>document.querySelectorAll('#comptes .cFond').forEach(remplirSelectFond));  // v1.14
  if(['bourse','systeme','meteo','reseau'].includes(o))actualiserEtat().then(()=>{if(o==='bourse')chargerFonds()});
}
document.querySelectorAll('#onglets button').forEach(b=>b.onclick=()=>ouvrir(b.dataset.o));

// Changements non enregistrés : le bouton « Enregistrer » passe à l'orange.
function marquer(oui){$('enregistrer').classList.toggle('attention',oui);$('enregistrer').textContent=t('Enregistrer')+(oui?' •':'')}
document.addEventListener('input',e=>{const s=e.target.closest('section');if(s&&s.dataset.sauve!=='non'&&!e.target.id.startsWith('recherche'))marquer(true)});
// v1.16 : recherche d'un code sur Yahoo Finance (site en français ou en anglais selon la langue de la page)
const YAHOO=()=>LANGUE==='en'?'https://finance.yahoo.com':'https://fr.finance.yahoo.com';
function chercherAction(){const q=$('rechercheAction').value.trim();
  window.open(YAHOO()+(q?'/lookup/?s='+encodeURIComponent(q):'/'),'_blank','noopener')}
$('chercherAction').onclick=chercherAction;
$('rechercheAction').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();chercherAction()}});
window.addEventListener('beforeunload',e=>{if($('enregistrer').classList.contains('attention')){e.preventDefault();e.returnValue=''}});

// « Montrer sur l'écran »
document.querySelectorAll('button.montrer').forEach(b=>b.onclick=async()=>{
  if($('enregistrer').classList.contains('attention')){notifier('Enregistrez d’abord : l’écran montre les réglages enregistrés',true);return}
  try{const d=await(await fetch('/afficher?ecran='+b.dataset.ecran,{method:'POST'})).json();
    d.ok?notifier(t('Affiché sur l’écran')):notifier(trErr(d.erreur),true)}catch(e){notifier(t('Appareil injoignable'),true)}});

// ─── Comptes à rebours ───
function situation(d,h,annuel){
  if(!d)return['',''];let[a,m,j]=d.split('-').map(Number);const[hh,mm]=(h||'00:00').split(':').map(Number),now=new Date();
  if(annuel){a=now.getFullYear()-1;while(new Date(a,m-1,j+1)<=now)a++}
  const cible=new Date(a,m-1,j,hh,mm),fin=new Date(a,m-1,j+1);
  if(now<cible){const s=(cible-now)/1000,jours=Math.floor(s/86400);
    return['ok',jours>=1?f('J-{0}',jours)+(annuel?f(' (le {0})',cible.toLocaleDateString(LOC)):''):f('dans {0} h {1} min',Math.floor(s/3600),Math.floor(s%3600/60))]}
  return now<fin?['ok',t('Jour J !')]:['err',t('date passée : ne s’affichera pas')]}
function etatCompte(d){const q=s=>d.querySelector(s),s=q('.etat'),nom=q('.nom').value.trim(),al=alerteTexte(nom);
  if(!nom&&!q('.date').value){s.textContent='';s.className='etat';return}
  if(!nom){s.textContent=t('sans nom : ne sera pas enregistré');s.className='etat';return}
  if(!q('.date').value){s.textContent=t('date manquante');s.className='etat err';return}
  const[c,x]=situation(q('.date').value,q('.heure').value,q('.annuel').checked);
  s.textContent=al||x;s.className='etat '+(al?'err':c)}
// v1.14 : 8 comptes au plus, ajout et suppression, couleurs, vitesse des effets, image de fond.
const MAX_COMPTES=8,EXEMPLES_COMPTE=['ex. Noël','ex. Anniv. Léa','ex. Vacances'];
const COULEURS_COMPTE=[['blanc','Blanc'],['jaune','Jaune'],['cyan','Cyan'],['vert','Vert'],['orange','Orange'],['rouge','Rouge'],['arc-en-ciel','Arc-en-ciel']];
const VITESSES_EFFETS=[['lente','Lente'],['normale','Normale'],['rapide','Rapide']];
let NOMS_IMAGES=null;  // images de l'appareil (fonds possibles), null = pas encore chargées
async function chargerNomsImages(){try{const d=await(await fetch('/images.json')).json();
  NOMS_IMAGES=d.images.filter(i=>!i.ignoree).map(i=>i.nom).sort((a,b)=>a.localeCompare(b))}catch(e){}}
function remplirSelectFond(s){const v=s.dataset.valeur||'';s.innerHTML='';s.add(new Option('Aucune (fond noir)',''));
  (NOMS_IMAGES||[]).forEach(n=>s.add(new Option(n,n)));
  if(v&&![...s.options].some(o=>o.value===v))s.add(new Option(NOMS_IMAGES?v+t(' (introuvable sur l’appareil : fond noir)'):v,v));s.value=v}
function majBoutonAjout(){const n=$('comptes').children.length,b=$('ajouterCompte');b.disabled=n>=MAX_COMPTES;
  b.textContent=n>=MAX_COMPTES?f('{0} comptes à rebours au maximum',MAX_COMPTES):t('+ Ajouter un compte à rebours')}
function ajouterCompte(c={}){
  const box=$('comptes');if(box.children.length>=MAX_COMPTES)return;
  const d=document.createElement('div');d.className='compte';
  const opts=(l,v)=>l.map(([k,x])=>'<option value="'+k+'"'+(k===v?' selected':'')+'>'+x+'</option>').join('');
  d.innerHTML='<input class="nom" maxlength="20" placeholder="'+EXEMPLES_COMPTE[box.children.length%3]+'">'+
    '<input type="date" class="date"><input type="time" class="heure">'+
    '<label class="case"><input type="checkbox" class="annuel"> tous les ans</label>'+
    '<button type="button" class="suppr danger" title="Supprimer ce compte à rebours">✕</button>'+
    '<div class="options"><label>Couleur du nom<select class="cNom">'+opts(COULEURS_COMPTE,c.couleur_nom||'jaune')+'</select></label>'+
    '<label>Couleur du décompte<select class="cDec">'+opts(COULEURS_COMPTE,c.couleur||'cyan')+'</select></label>'+
    '<label>Vitesse des effets<select class="cVit">'+opts(VITESSES_EFFETS,c.vitesse||'normale')+'</select></label>'+
    '<label>Image de fond<select class="cFond"></select></label></div><span class="etat"></span>';
  box.appendChild(d);
  const q=s=>d.querySelector(s);
  q('.nom').value=c.nom||'';q('.date').value=c.date||'';q('.heure').value=c.heure&&c.heure!=='00:00'?c.heure:'';q('.annuel').checked=!!c.annuel;
  q('.cFond').dataset.valeur=c.fond||'';remplirSelectFond(q('.cFond'));
  q('.cFond').addEventListener('input',e=>{e.target.dataset.valeur=e.target.value});
  d.addEventListener('input',()=>etatCompte(d));
  q('.suppr').onclick=()=>{d.remove();majBoutonAjout();marquer(true)};
  etatCompte(d);majBoutonAjout()}

// ─── Messages défilants (v1.17 : 6 au plus, horaires, infos du moment, symboles) ───
const MAX_MESSAGES=6;
const INFOS_EN={'{heure}':'{time}','{jour}':'{day}','{meteo}':'{weather}','{fete}':'{nameday}'};
const LETTRES_JOURS=()=>LANGUE==='en'?['M','T','W','T','F','S','S']:['L','M','M','J','V','S','D'];
const NOMS_JOURS=()=>LANGUE==='en'?['Monday','Tuesday','Wednesday','Thursday','Friday','Saturday','Sunday']:['lundi','mardi','mercredi','jeudi','vendredi','samedi','dimanche'];
let dernierChampMessage=null;
function insererDansMessage(s){
  let c=dernierChampMessage;if(!c||!c.isConnected)c=document.querySelector('#messages .txt');if(!c)return;
  const a=c.selectionStart??c.value.length,b=c.selectionEnd??c.value.length;
  if(c.value.length-(b-a)+s.length>120){notifier(t('120 caractères au maximum'),true);return}
  c.value=c.value.slice(0,a)+s+c.value.slice(b);c.focus();c.setSelectionRange(a+s.length,a+s.length);
  c.dispatchEvent(new Event('input',{bubbles:true}))}
function majBoutonMessage(){const n=$('messages').children.length,b=$('ajouterMessage');b.disabled=n>=MAX_MESSAGES;
  b.textContent=n>=MAX_MESSAGES?f('{0} messages au maximum',MAX_MESSAGES):t('+ Ajouter un message')}
// Même règle que messageActif() de l'appareil (sequence.h).
function etatMessage(d){
  const q=s=>d.querySelector(s),s=q('.etat'),txt=q('.txt').value;
  q('.alerte').textContent=alerteTexte(txt);
  const ecrire=(m,c)=>{s.textContent=m;s.className='etat '+c};
  if(!txt.trim())return ecrire(t('vide : ne sera pas enregistré'),'');
  const jours=[...d.querySelectorAll('.jours input')].map(x=>x.checked);
  const de=q('.de').value,a=q('.a').value,du=q('.du').value,au=q('.au').value,annuel=q('.annuel').checked;
  if(!jours.some(Boolean))return ecrire(t('choisissez au moins un jour'),'err');
  if(!de!==!a)return ecrire(t('indiquez l’heure de début et l’heure de fin'),'err');
  if(!du!==!au)return ecrire(t('indiquez la date de début et la date de fin'),'err');
  if(du&&!annuel&&au<du)return ecrire(t('la date de fin est avant celle de début'),'err');
  const now=new Date();
  if(du){const md=x=>Number(x.slice(5,7))*100+Number(x.slice(8,10)),n=x=>Number(x.replace(/-/g,''));
    if(annuel){const auj=(now.getMonth()+1)*100+now.getDate(),d1=md(du),d2=md(au);
      if(d1<=d2?(auj<d1||auj>d2):(auj<d1&&auj>d2))return ecrire(f('pas en ce moment : du {0} au {1}, tous les ans',
        new Date(du+'T12:00').toLocaleDateString(LOC,{day:'numeric',month:'long'}),new Date(au+'T12:00').toLocaleDateString(LOC,{day:'numeric',month:'long'})),'')}
    else{const auj=now.getFullYear()*10000+(now.getMonth()+1)*100+now.getDate();
      if(auj>n(au))return ecrire(t('période terminée : ne passera plus'),'err');
      if(auj<n(du))return ecrire(f('pas encore : à partir du {0}',new Date(du+'T12:00').toLocaleDateString(LOC)),'')}}
  if(!jours[(now.getDay()+6)%7])return ecrire(t('pas aujourd’hui'),'');
  if(de&&de!==a){const m=x=>Number(x.slice(0,2))*60+Number(x.slice(3,5)),d1=m(de),d2=m(a),mn=now.getHours()*60+now.getMinutes();
    if(d1<d2?(mn<d1||mn>=d2):(mn<d1&&mn>=d2))return ecrire(f('pas en ce moment : de {0} à {1}',de,a),'')}
  ecrire(t('passe en ce moment'),'ok')}
function ajouterMessage(m={}){
  const box=$('messages');if(box.children.length>=MAX_MESSAGES)return;
  const d=document.createElement('div');d.className='message';
  const opts=(l,v)=>l.map(([k,x])=>'<option value="'+k+'"'+(k===v?' selected':'')+'>'+x+'</option>').join('');
  const j=/^[01]{7}$/.test(m.jours||'')?m.jours:'1111111';
  d.innerHTML='<label class="texte">Texte<input class="txt" maxlength="120" placeholder="ex. Joyeux anniversaire !"></label>'+
    '<button type="button" class="suppr danger" title="Supprimer ce message">✕</button><div class="alerte"></div>'+
    '<div class="options"><label>Couleur<select class="mCoul">'+opts(COULEURS_COMPTE,m.couleur||'arc-en-ciel')+'</select></label>'+
    '<label>Vitesse<select class="mVit">'+opts(VITESSES_EFFETS,m.vitesse||'normale')+'</select></label></div>'+
    '<div class="jours"><span>Jours :</span>'+LETTRES_JOURS().map((l,k)=>'<label title="'+NOMS_JOURS()[k]+'"><input type="checkbox"'+
      (j[k]==='1'?' checked':'')+'><b>'+l+'</b></label>').join('')+'</div>'+
    '<div class="options"><label>Heures : de<input type="time" class="de"></label><label>à<input type="time" class="a"></label>'+
    '<label>Période : du<input type="date" class="du"></label><label>au<input type="date" class="au"></label>'+
    '<label class="case"><input type="checkbox" class="annuel"> tous les ans</label></div>'+
    '<span class="etat"></span><button type="button" class="montrerMsg">Montrer sur l\'écran</button>';
  box.appendChild(d);
  const q=s=>d.querySelector(s);
  q('.txt').value=m.texte||'';q('.de').value=m.de||'';q('.a').value=m.a||'';q('.du').value=m.du||'';q('.au').value=m.au||'';
  q('.annuel').checked=!!m.annuel;
  q('.txt').addEventListener('focus',()=>{dernierChampMessage=q('.txt')});
  d.addEventListener('input',()=>etatMessage(d));
  q('.suppr').onclick=()=>{d.remove();majBoutonMessage();marquer(true)};
  q('.montrerMsg').onclick=async()=>{
    if($('enregistrer').classList.contains('attention')){notifier('Enregistrez d’abord : l’écran montre les réglages enregistrés',true);return}
    const n=[...box.children].filter(x=>x.querySelector('.txt').value.trim()).indexOf(d);
    if(n<0){notifier(t('vide : ne sera pas enregistré'),true);return}
    try{const r=await(await fetch('/afficher?ecran=message&n='+n,{method:'POST'})).json();
      r.ok?notifier(t('Affiché sur l’écran')):notifier(trErr(r.erreur),true)}catch(e){notifier(t('Appareil injoignable'),true)}};
  etatMessage(d);majBoutonMessage()}
function lireMessages(){
  return [...$('messages').children].filter(d=>d.querySelector('.txt').value.trim()).map(d=>{const q=s=>d.querySelector(s);
    const o={texte:q('.txt').value.trim(),couleur:q('.mCoul').value,vitesse:q('.mVit').value,
      jours:[...d.querySelectorAll('.jours input')].map(x=>x.checked?'1':'0').join('')};
    if(q('.de').value||q('.a').value){o.de=q('.de').value;o.a=q('.a').value}
    if(q('.du').value||q('.au').value){o.du=q('.du').value;o.au=q('.au').value;o.annuel=q('.annuel').checked}
    return o})}

// ─── Luminosité : crans = paliers réels de l'écran, aperçu immédiat ───
const NIVEAUX=[0,3,6,10,13,16,19,23,26,32,39,45,55,65,77,90,100];
const cran=p=>{let m=0;NIVEAUX.forEach((v,i)=>{if(Math.abs(v-p)<Math.abs(NIVEAUX[m]-p))m=i});return m};
function montrerNiveau(id){const p=NIVEAUX[$(id).value];$(id==='lJour'?'vJour':'vNuit').textContent=p?p+' %':'éteint'}
let apercuActif=false,apercuSuivant=null;
async function apercu(p){apercuSuivant=p;if(apercuActif)return;apercuActif=true;
  while(apercuSuivant!==null){const v=apercuSuivant;apercuSuivant=null;
    for(let essai=0;essai<2;essai++){try{if((await fetch('/luminosite?pct='+v,{method:'POST'})).ok)break}catch(e){}
      await new Promise(r=>setTimeout(r,300))}}
  apercuActif=false}

// ─── Réglages : construction, remplissage, lecture ───
function construire(){
  for(let i=0;i<10;i++){const d=document.createElement('div');d.className='actif';
    d.innerHTML='<input id="a'+i+'" list="catalogue" autocomplete="off" placeholder="vide"><span class="etat" id="e'+i+'"></span>';
    $('actions').appendChild(d)}
  for(let i=0;i<8;i++){const s=document.createElement('select');s.id='o'+i;s.title=f('Étape {0}',i+1);
    ECRANS.forEach(([v,l])=>s.add(new Option((v?(i+1)+'. ':'')+t(l),v)));$('ordre').appendChild(s)}
  $('ajouterCompte').onclick=()=>{ajouterCompte();const d=$('comptes').lastElementChild;if(d)d.querySelector('.nom').focus()};
  $('ajouterMessage').onclick=()=>{ajouterMessage();const d=$('messages').lastElementChild;if(d)d.querySelector('.texte').focus()};
  // Symboles et infos du moment : insérés là où était le curseur, dans le dernier message touché.
  ['♥','☺','♪','♫','☼','♦','♣','♠','{heure}','{date}','{jour}','{temp}','{meteo}','{fete}'].forEach(s=>{
    const b=document.createElement('button');b.type='button';b.textContent=LANGUE==='en'?(INFOS_EN[s]||s):s;
    b.onmousedown=e=>e.preventDefault();  // garde le curseur dans le champ
    b.onclick=()=>insererDansMessage(LANGUE==='en'?(INFOS_EN[s]||s):s);$('inserer').appendChild(b)});
  ['lJour','lNuit'].forEach(id=>$(id).addEventListener('input',()=>{montrerNiveau(id);apercu(NIVEAUX[$(id).value])}));
}
function remplir(r){
  $('villeNom').value=r.ville.nom;$('lat').value=r.ville.lat;$('lon').value=r.ville.lon;
  for(let i=0;i<10;i++)$('a'+i).value=r.actions[i]||'';
  for(let i=0;i<8;i++)$('o'+i).value=r.ordre[i]||'';
  $('dHorloge').value=r.durees.horloge;$('dMeteo').value=r.durees.meteo;$('dBourse').value=r.durees.bourse;
  $('dImage').value=r.durees.image;$('nImages').value=r.durees.images_par_passage;$('dCompte').value=r.durees.compte||6;
  $('dEphem').value=r.durees.ephemeride||6;$('alertePluie').checked=r.alerte_pluie!==false;
  $('lJour').value=Math.max(1,cran(r.luminosite.jour));$('lNuit').value=cran(r.luminosite.nuit);
  montrerNiveau('lJour');montrerNiveau('lNuit');
  $('nDebut').value=r.luminosite.nuit_debut;$('nFin').value=r.luminosite.nuit_fin;
  $('mMeteo').value=r.maj.meteo;
  const sec=String(r.maj.bourse_s||r.maj.bourse*60);  // v1.9 : en secondes
  if(![...$('mBourse').options].some(o=>o.value===sec))$('mBourse').add(new Option(sec%60?f('toutes les {0} secondes',sec):f('toutes les {0} minutes',sec/60),sec));
  $('langue').value=r.langue==='en'?'en':'fr';
  $('devise').value=r.devise||'EUR';  // v1.11
  $('mBourse').value=sec;
  $('graphique').checked=r.bourse_graphique!==false;
  const bo=r.bourse||{};
  $('bCNom').value=(bo.couleur_nom||COULEURS_BOURSE.nom).toLowerCase();$('bCPrix').value=(bo.couleur_prix||COULEURS_BOURSE.prix).toLowerCase();
  fondEnregistre=bo.fond||'';$('bFond').dataset.valeur=fondEnregistre;choisirFond();
  document.querySelectorAll('[data-anim]').forEach(c=>c.checked=!bo.animations||bo.animations.includes(c.dataset.anim));  // v1.23
  $('vAnim').value=bo.vitesse_animations||'normale';
  { const d=String(bo.depart_compteur||0),s=$('dCompteur');  // valeur hors liste (réglée à la main) : ajoutée
    if(![...s.options].some(o=>o.value===d))s.add(new Option(d+' %',d));s.value=d; }
  // v1.17 : liste « messages » (ancien format : un seul « message »)
  const lm=r.messages||(r.message&&r.message.texte?[r.message]:[]);
  $('messages').innerHTML='';lm.forEach(m=>ajouterMessage(m));if(!lm.length)ajouterMessage();
  if(r.horloge_style)$('hStyle').value=r.horloge_style;
  const h=r.horloge||{};
  $('cChiffres').value=(h.couleur_chiffres||COULEURS_ORIGINE.chiffres).toLowerCase();
  $('cSecondes').value=(h.couleur_secondes||COULEURS_ORIGINE.secondes).toLowerCase();
  $('cDate').value=(h.couleur_date||COULEURS_ORIGINE.date).toLowerCase();
  $('cMinutes').value=(h.couleur_minutes||h.couleur_chiffres||COULEURS_ORIGINE.minutes).toLowerCase();
  $('cDeuxPoints').value=(h.couleur_deux_points||h.couleur_chiffres||COULEURS_ORIGINE.deuxPoints).toLowerCase();
  $('f12h').checked=!!h.format_12h;$('secondes').checked=!!h.secondes;  // v1.19
  const he=r.heure||{};if(he.fuseau)$('fuseau').dataset.valeur=he.fuseau,$('fuseau').value=he.fuseau;$('ntp').value=he.serveur_ntp||'';
  if(r.bourse_periode)$('periode').value=r.bourse_periode;
  $('modeNuit').checked=r.luminosite.mode_nuit!==false;
  $('bMulti').checked=h.blocs_multicolores!==false;if(h.vitesse_blocs)$('bVitesse').value=h.vitesse_blocs;
  const u=r.meteo_unites||{};if(u.temperature)$('uTemp').value=u.temperature;if(u.vent)$('uVent').value=u.vent;
  if(u.pression)$('uPression').value=u.pression;
  $('comptes').innerHTML='';(r.comptes||[]).forEach(c=>ajouterCompte(c));if(!$('comptes').children.length)ajouterCompte();
  marquer(false);
}
function lire(){
  const n=id=>Number($(id).value);
  return {ville:{nom:$('villeNom').value.trim(),lat:$('lat').value.trim().replace(',','.'),lon:$('lon').value.trim().replace(',','.')},
    actions:[...Array(10).keys()].map(i=>$('a'+i).value.trim().toUpperCase()).filter(Boolean),
    ordre:[...Array(8).keys()].map(i=>$('o'+i).value).filter(Boolean),
    durees:{horloge:n('dHorloge'),meteo:n('dMeteo'),bourse:n('dBourse'),image:n('dImage'),images_par_passage:n('nImages'),compte:n('dCompte'),ephemeride:n('dEphem')},
    alerte_pluie:$('alertePluie').checked,
    horloge_style:$('hStyle').value,
    horloge:{couleur_chiffres:$('cChiffres').value,couleur_secondes:$('cSecondes').value,couleur_date:$('cDate').value,
      couleur_minutes:$('cMinutes').value,couleur_deux_points:$('cDeuxPoints').value,format_12h:$('f12h').checked,secondes:$('secondes').checked,
      blocs_multicolores:$('bMulti').checked,vitesse_blocs:$('bVitesse').value},
    heure:{fuseau:$('fuseau').value||$('fuseau').dataset.valeur||'Europe/Paris',serveur_ntp:$('ntp').value.trim()},
    bourse_periode:$('periode').value,
    meteo_unites:{temperature:$('uTemp').value,vent:$('uVent').value,pression:$('uPression').value},
    messages:lireMessages(),
    comptes:[...$('comptes').children].filter(d=>d.querySelector('.nom').value.trim()).map(d=>{const q=s=>d.querySelector(s);
      return {nom:q('.nom').value.trim(),date:q('.date').value,heure:q('.heure').value||'00:00',annuel:q('.annuel').checked,
        couleur_nom:q('.cNom').value,couleur:q('.cDec').value,vitesse:q('.cVit').value,fond:q('.cFond').dataset.valeur||''}}),
    luminosite:{jour:NIVEAUX[n('lJour')],nuit:NIVEAUX[n('lNuit')],nuit_debut:n('nDebut'),nuit_fin:n('nFin'),mode_nuit:$('modeNuit').checked},
    maj:{meteo:n('mMeteo'),bourse_s:n('mBourse')},
    bourse:{couleur_nom:$('bCNom').value,couleur_prix:$('bCPrix').value,fond:fondChoisi(),
      animations:[...document.querySelectorAll('[data-anim]:checked')].map(c=>c.dataset.anim),vitesse_animations:$('vAnim').value,depart_compteur:+$('dCompteur').value},
    langue:$('langue').value,devise:$('devise').value,
    bourse_graphique:$('graphique').checked};
}
// Image de fond de la Bourse II : la valeur choisie est gardée dans
// data-valeur (la liste des images de l'appareil peut arriver avant ou après
// les réglages, ou pas du tout).
const fondChoisi=()=>$('bFond').dataset.valeur||'';
function apercuFond(){const v=fondChoisi(),i=$('bFondApercu');i.hidden=!v;if(v)i.src='/image/'+encodeURIComponent(v)}
let FONDS_LUS=false;  // v1.22 : « introuvable » seulement si la liste des images a vraiment été lue
function choisirFond(){const s=$('bFond'),v=fondChoisi();
  if(s.options.length){if(v&&![...s.options].some(o=>o.value===v))s.add(new Option(FONDS_LUS?v+t(' (introuvable sur l’appareil : fond noir)'):v,v));s.value=v}
  apercuFond()}
async function chargerFonds(){
  try{const d=await(await fetch('/images.json')).json(),s=$('bFond');
    const noms=d.images.filter(i=>!i.ignoree).map(i=>i.nom).sort((a,b)=>a.localeCompare(b));
    FONDS_LUS=true;s.innerHTML='';s.add(new Option('Aucune (fond noir)',''));noms.forEach(n=>s.add(new Option(n,n)));choisirFond()}catch(e){}}
async function envoyer(url,corps){
  const r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(corps||{})});
  const d=await r.json();if(!d.ok)throw new Error(trErr(d.erreur)||t('refusé'));return d;
}
// Ajoute un écran à la première étape libre de l'ordre s'il n'y est pas déjà.
function ajouterAOrdre(nom){const v=[...Array(8).keys()].map(i=>$('o'+i).value);
  if(v.includes(nom))return 'deja';const libre=v.indexOf('');if(libre<0)return 'plein';$('o'+libre).value=nom;return 'ajoute'}
$('enregistrer').onclick=async()=>{
  if(!REGLAGES_LUS){notifier(REGLAGES_NON_LUS,true);return}  // v1.22 : n'écrase jamais les réglages avec une page vide
  const ajouts=[],manque=[];
  if(lireMessages().length){const r=ajouterAOrdre('message');if(r==='ajoute')ajouts.push(t('Message'));if(r==='plein')manque.push(t('Message'))}
  if([...document.querySelectorAll('#comptes .nom')].some(x=>x.value.trim())){const r=ajouterAOrdre('compte');if(r==='ajoute')ajouts.push(t('Compte à rebours'));if(r==='plein')manque.push(t('Compte à rebours'))}
  if(fondChoisi()&&fondChoisi()!==fondEnregistre){const r=ajouterAOrdre('bourse2');if(r==='ajoute')ajouts.push(t('Bourse II'));if(r==='plein')manque.push(t('Bourse II'))}
  const autreLangue=$('langue').value!==LANGUE;
  try{const d=await envoyer('/reglages',lire());remplir(d.reglages);
    if(autreLangue){marquer(false);location.reload();return}  // v1.10 : la page repart dans la nouvelle langue
    if(manque.length)notifier(f('Enregistré, mais plus d’étape libre pour : {0} (onglet Écrans)',manque.join(', ')),true);
    else notifier(t('Enregistré, appliqué tout de suite')+(ajouts.length?f(' · ajouté à l’ordre : {0}',ajouts.join(', ')):''));
    setTimeout(actualiserEtat,1500)}
  catch(e){notifier(t('Refusé : ')+e.message,true)}};
$('langue').oninput=()=>{marquer(true);notifier('Enregistrez pour changer de langue · Save to change the language')};
$('couleursOrigine').onclick=()=>{$('cChiffres').value=COULEURS_ORIGINE.chiffres;$('cSecondes').value=COULEURS_ORIGINE.secondes;
  $('cDate').value=COULEURS_ORIGINE.date;$('cMinutes').value=COULEURS_ORIGINE.minutes;$('cDeuxPoints').value=COULEURS_ORIGINE.deuxPoints;marquer(true)};
$('bCOrigine').onclick=()=>{$('bCNom').value=COULEURS_BOURSE.nom;$('bCPrix').value=COULEURS_BOURSE.prix;marquer(true)};
$('bFond').addEventListener('input',()=>{$('bFond').dataset.valeur=$('bFond').value;apercuFond()});
$('defaut').onclick=async()=>{
  if(!confirm(t('Revenir aux valeurs par défaut ? (les images et le WiFi ne sont pas touchés)')))return;
  try{const d=await envoyer('/reglages/defaut');const l=d.reglages.langue;remplir(d.reglages);REGLAGES_LUS=true;
    if((l==='en'?'en':'fr')!==LANGUE){location.reload();return}notifier(t('Valeurs par défaut rétablies'))}
  catch(e){notifier(t('Échec : ')+e.message,true)}};
$('redemarrer').onclick=async()=>{if(!confirm(t('Redémarrer l’appareil ?')))return;
  try{await fetch('/redemarrer')}catch(e){}notifier(t('Redémarrage… (environ 15 s)'))};

// ─── Météo : recherche de ville ───
$('chercher').onclick=async()=>{
  const q=$('recherche').value.trim();if(!q)return;$('resultats').textContent='Recherche…';
  try{const d=await(await fetch('https://geocoding-api.open-meteo.com/v1/search?count=5&language='+LANGUE+'&name='+encodeURIComponent(q))).json();
    const liste=d.results||[];$('resultats').innerHTML='';
    if(!liste.length){$('resultats').textContent='Aucune ville trouvée.';return}
    liste.forEach(v=>{const b=document.createElement('button');
      b.textContent=v.name+' — '+[v.admin2||v.admin1,v.country].filter(Boolean).join(', ');
      b.onclick=()=>{$('villeNom').value=v.name;$('lat').value=v.latitude.toFixed(4);$('lon').value=v.longitude.toFixed(4);
        $('resultats').innerHTML='';marquer(true);notifier('Ville choisie : pensez à enregistrer')};
      $('resultats').appendChild(b)})}
  catch(e){$('resultats').textContent='Recherche impossible (pas d’accès à Internet ?)'}};
$('recherche').addEventListener('keydown',e=>{if(e.key==='Enter')$('chercher').click()});

// ─── État (cours, luminosité, onglet Système), toutes les 5 s sur Bourse et Système ───
const CAUSES={'mise sous tension':'mise sous tension','redemarrage demande':'redémarrage demandé','plantage':'plantage',
  'chien de garde (interruptions)':'chien de garde (interruptions)','chien de garde (tache bloquee)':'chien de garde (tâche bloquée)',
  'chien de garde':'chien de garde','baisse de tension':'baisse de tension','reveil':'réveil','autre':'autre'};
function duree(s){const j=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(j?j+' '+t('j')+' ':'')+(j||h?h+' h ':'')+m+' min'}
async function actualiserEtat(){
  try{const e=await(await fetch('/etat.json')).json();
    $('version').textContent=e.firmware||'';
    if(e.luminosite)$('modeLum').textContent=(e.luminosite.apercu?t('Aperçu en cours. '):f('En ce moment : réglage de {0}. ',t(e.luminosite.mode)));
    for(let i=0;i<10;i++){const s=$('e'+i),code=$('a'+i).value.trim().toUpperCase(),b=(e.bourse||[]).find(x=>x.code===code);
      s.className='etat';
      if(!code){s.textContent='';continue}
      if(!b){s.textContent='non enregistré';continue}
      if(b.ok){  // v1.11 : symbole de la devise d'affichage (ou devise d'origine)
        s.textContent=b.nom+' · '+b.prix.toLocaleString(LOC,{maximumFractionDigits:2})+' '+(b.unite||b.devise)+(b.converti?t(' (converti)'):'');
        s.className='etat ok'}
      else if(b.tente){s.textContent='introuvable chez Yahoo';s.className='etat err'}
      else s.textContent='vérification…'}
    if(e.pluie)$('etatPluie').textContent=e.pluie.attendue?f('En ce moment : pluie prévue dans {0} min.',e.pluie.dans_min):t('En ce moment : pas de pluie annoncée dans l’heure (ou il pleut déjà).');
    const ok=(e.bourse||[]).filter(b=>b.ok).length,sig=t(e.rssi>-60?'bon':e.rssi>-72?'correct':'faible');
    const lignes=[['Firmware',e.firmware+(e.valide?'':t(' (validation en cours)'))],['En marche depuis',duree(e.en_marche_s)],
      ['Dernier démarrage',t(CAUSES[e.cause_demarrage]||e.cause_demarrage||'—')+(e.etape_avant_redemarrage?f(' (en cours à ce moment : {0})',e.etape_avant_redemarrage):'')],['Écran affiché',t(e.ecran)+(e.image_affichee?' ('+e.image_affichee.replace('/image/','')+')':'')],
      ['Météo',e.meteo?f('reçue il y a {0} min',Math.round(e.meteo.age_s/60)):t('pas encore reçue')],['Bourse',f('{0} cours sur {1}',ok,(e.bourse||[]).length)],
      ['Images',f('{0} affichables',e.images)],['WiFi',f('signal {0} ({1} dBm)',sig,e.rssi)+(e.ip?f(' · adresse {0}',e.ip):'')],
      ['Mémoire libre',ko(e.memoire_libre)],['Dernière erreur',e.derniere_erreur||t('aucune')]];
    $('etats').innerHTML='';lignes.forEach(([a,b])=>{const tr=$('etats').insertRow();tr.insertCell().textContent=t(a);tr.insertCell().textContent=b})
    // Onglet Réseau
    const src=t({page:'choisi sur cette page',origine:'réseau d’origine',geekmagic:'repris du firmware GeekMagic',secours:'aucun : point d’accès de configuration actif'}[e.wifi_source]||'');
    $('etatWifi').innerHTML='';
    [['Réseau',(e.wifi_ssid||'—')+(src?' ('+src+')':'')],['Signal',f('{0} ({1} dBm)',sig,e.rssi)],['Adresse de l’écran',e.ip||'—']]
      .forEach(([a,b])=>{const tr=$('etatWifi').insertRow();tr.insertCell().textContent=t(a);tr.insertCell().textContent=b});
    $('echecWifi').textContent=e.wifi_echec?f('Au dernier démarrage, le réseau « {0} » n’a pas répondu : retour au réseau d’origine.',e.wifi_echec):'';
    $('oublierWifi').hidden=!e.wifi_enregistre;
    if(e.wifi_enregistre)$('oublierWifi').textContent=f('Oublier « {0} » et revenir au réseau d’origine',e.wifi_enregistre)}
  catch(e){}
}
setInterval(()=>{if(['bourse','systeme','meteo','reseau'].includes(onglet))actualiserEtat()},5000);

// ─── Fuseaux horaires (liste fournie par l'appareil) ───
// v1.9 : rangés par groupe (Europe, Outre-mer, Afrique, Amériques, Asie, Océanie, Autres).
const chargerFuseaux=()=>fetch('/fuseaux.json').then(r=>r.json()).then(l=>{const s=$('fuseau'),g={};
  l.forEach(z=>{const k=z.groupe||'Autres';if(!g[k]){g[k]=document.createElement('optgroup');g[k].label=t(k);s.appendChild(g[k])}
    g[k].appendChild(new Option(t(z.libelle)+' — '+z.nom,z.nom))});
  if(s.dataset.valeur)s.value=s.dataset.valeur}).catch(()=>{});

// ─── Réseau WiFi ───
$('wVoir').oninput=()=>$('wMdp').type=$('wVoir').checked?'text':'password';
$('chercherWifi').onclick=async()=>{
  const l=$('listeWifi');l.textContent='Recherche… (quelques secondes)';$('chercherWifi').disabled=true;
  try{let d=await(await fetch('/wifi/recherche?nouvelle=1')).json();
    for(let i=0;i<20&&d.etat!=='fini';i++){await new Promise(r=>setTimeout(r,1000));d=await(await fetch('/wifi/recherche')).json()}
    l.innerHTML='';if(d.etat!=='fini'||!d.reseaux.length){l.textContent='Aucun réseau trouvé.';return}
    d.reseaux.sort((a,b)=>b.rssi-a.rssi).forEach(w=>{const b=document.createElement('button');b.style.cssText='display:block;width:100%;text-align:left;margin-top:6px';
      const q=w.rssi>-60?'●●●':w.rssi>-72?'●●○':'●○○';b.textContent=q+'  '+w.ssid+(w.securise?'':t('  (ouvert)'))+f('  · canal {0}',w.canal);
      b.onclick=()=>{$('wSsid').value=w.ssid;$('wMdp').value='';$('wMdp').focus()};l.appendChild(b)})}
  catch(e){l.textContent='Recherche impossible.'}
  finally{$('chercherWifi').disabled=false}};
$('wEnregistrer').onclick=async()=>{
  const ssid=$('wSsid').value.trim(),mdp=$('wMdp').value;
  if(!ssid){notifier(t('Choisissez ou saisissez un réseau'),true);return}
  if(mdp&&(mdp.length<8||mdp.length>63)){notifier(t('Mot de passe : 8 à 63 caractères'),true);return}
  if(!confirm(f('Connecter l’écran au réseau « {0} » ? Il va redémarrer ; s’il n’y arrive pas, il reviendra seul au réseau actuel.',ssid)))return;
  try{const d=await envoyer('/wifi',{ssid,mdp});$('wMdp').value='';
    $('infoWifi').textContent=f('Enregistré. Redémarrage… Si l’écran rejoint « {0} » sur une autre box, cherchez sa nouvelle adresse dans la box ; sinon cette page se met à jour toute seule.',ssid);
    const t0=Date.now(),attendre=async()=>{try{await fetch('/v.json',{cache:'no-store'});if(Date.now()-t0>8000){actualiserEtat();$('infoWifi').textContent=t('L’écran est de retour (voir « WiFi actuel » ci-dessus).');return}}catch(e){}
      if(Date.now()-t0<120000)setTimeout(attendre,3000)};setTimeout(attendre,6000)}
  catch(e){notifier(t('Refusé : ')+e.message,true)}};
$('oublierWifi').onclick=async()=>{if(!confirm(t('Revenir au réseau d’origine ? L’écran va redémarrer.')))return;
  try{await envoyer('/wifi/oublier');notifier(t('Redémarrage sur le réseau d’origine…'))}catch(e){notifier(t('Échec : ')+e.message,true)}};

// ─── Notification instantanée ───
function lienNotif(){const p=new URLSearchParams({texte:$('nTexte').value.trim()||t('Bonjour')});
  if($('nCouleur').value!=='jaune')p.set('couleur',$('nCouleur').value);if($('nFois').value!=='3')p.set('fois',$('nFois').value);
  return location.origin+'/notifier?'+p.toString().replace(/\+/g,'%20')}
function majLien(){$('nLien').value=lienNotif();$('nAlerte').textContent=alerteTexte($('nTexte').value)}
['nTexte','nCouleur','nFois'].forEach(id=>$(id).addEventListener('input',majLien));
$('nEnvoyer').onclick=async()=>{if(!$('nTexte').value.trim()){notifier(t('Écrivez d’abord un texte'),true);return}
  try{const d=await(await fetch(lienNotif())).json();
    d.ok?notifier(d.en_attente>1?f('Envoyée (attend son tour : {0} en file)',d.en_attente):t('Envoyée : regardez l’écran')):notifier(trErr(d.erreur),true)}
  catch(e){notifier(t('Appareil injoignable'),true)}};
$('nCopier').onclick=async()=>{try{await navigator.clipboard.writeText($('nLien').value);notifier(t('Lien copié'))}
  catch(e){$('nLien').select();notifier(t('Sélectionné : faites Ctrl+C'),true)}};
majLien();

// ─── Images ───
let nomsImages=[];
async function chargerImages(){
  const liste=$('listeImages');liste.textContent='Chargement…';
  try{const d=await(await fetch('/images.json')).json();
    $('espaceTexte').textContent=f('{0} libres sur {1} · {2} fichier(s)',ko(d.total-d.utilise),ko(d.total),d.images.length);
    $('espaceBarre').style.width=(d.total?100*d.utilise/d.total:0)+'%';
    nomsImages=d.images.map(i=>i.nom);liste.innerHTML='';
    if(!d.images.length){liste.textContent='Aucune image.';return}
    d.images.sort((a,b)=>a.nom.localeCompare(b.nom));
    for(const im of d.images){const c=document.createElement('div');
      c.className='vignette'+(im.ignoree?' ignoree':'')+(d.affichee==='/image/'+im.nom?' ecran':'');
      c.innerHTML='<img alt=""><div class="nomImg"></div><div class="infoImg"></div><div class="boutons"><button>Afficher</button><button class="danger">Supprimer</button></div>';
      c.querySelector('.nomImg').textContent=im.nom;
      c.querySelector('.infoImg').textContent=ko(im.taille)+(im.ignoree?t(' · hors défilement'):'')+(d.affichee==='/image/'+im.nom?t(' · à l’écran'):'');
      const[bA,bS]=c.querySelectorAll('button');bA.onclick=()=>afficherImage(im.nom);bS.onclick=()=>supprimerImage(im.nom);
      c.querySelector('img').dataset.src='/image/'+encodeURIComponent(im.nom)+'?t='+im.taille;
      liste.appendChild(c)}
    // vignettes une par une : l'appareil ne sert qu'une demande à la fois ;
    // v1.9 : une vignette ratée (appareil occupé) est redemandée une fois
    const charger=(img,src)=>new Promise(r=>{img.onload=()=>r(true);img.onerror=()=>r(false);img.src=src});
    for(const img of liste.querySelectorAll('img')){if(onglet!=='images')break;
      if(!await charger(img,img.dataset.src)){await new Promise(r=>setTimeout(r,1500));await charger(img,img.dataset.src+'&r=1')}}}
  catch(e){liste.textContent='Liste des images impossible à lire.'}
}
async function afficherImage(nom){
  try{const d=await(await fetch('/images/afficher?nom='+encodeURIComponent(nom),{method:'POST'})).json();
    d.ok?notifier(f('« {0} » à l’écran',nom)):notifier(trErr(d.erreur),true)}catch(e){notifier(t('Appareil injoignable'),true)}}
async function supprimerImage(nom){
  if(!confirm(f('Supprimer définitivement « {0} » de l’appareil ?',nom)))return;
  try{const d=await(await fetch('/images/supprimer?nom='+encodeURIComponent(nom),{method:'POST'})).json();
    d.ok?notifier(t('Image supprimée')):notifier(trErr(d.erreur),true)}catch(e){notifier(t('Appareil injoignable'),true)}
  chargerImages()}

// Envoi : photo recadrée en 64x32 dans le navigateur (JPG), GIF tel quel.
// v1.9 : recadrage à la main, comme la page d'origine : glisser pour déplacer,
// molette / pincement / curseur pour zoomer, pivoter d'un quart de tour.
let photo=null,gif=null,rot=0,echelle=1,ox=0,oy=0;  // ox, oy : décalage du centre, en pixels de l'écran
const nomSur=(base,ext)=>(base.replace(/\.[^.]*$/,'').normalize('NFD').replace(/[̀-ͯ]/g,'').replace(/[^A-Za-z0-9._-]/g,'_').replace(/^\.+/,'').slice(0,32)||'image')+ext;
const dims=()=>rot%2?[photo.naturalHeight,photo.naturalWidth]:[photo.naturalWidth,photo.naturalHeight];  // après rotation
function bornes(){const[w,h]=dims(),mini=Math.min(64/w,32/h),remplir=Math.max(64/w,32/h);return{mini,remplir,maxi:remplir*4}}
function limiter(){  // zoom entre « image entière » et 4 fois « remplir » ; pas de bord noir inutile
  const[w,h]=dims(),b=bornes();echelle=Math.min(b.maxi,Math.max(b.mini,echelle));
  const mx=Math.abs(w*echelle-64)/2,my=Math.abs(h*echelle-32)/2;ox=Math.max(-mx,Math.min(mx,ox));oy=Math.max(-my,Math.min(my,oy))}
function majZoom(){const b=bornes();$('zoomCadrage').value=b.maxi>b.mini?Math.round(1000*Math.log(echelle/b.mini)/Math.log(b.maxi/b.mini)):0}
function dessinerCadrage(){
  if(!photo)return;limiter();const x=$('toileImage').getContext('2d');
  x.setTransform(1,0,0,1,0,0);x.fillStyle='#000';x.fillRect(0,0,64,32);x.imageSmoothingEnabled=true;x.imageSmoothingQuality='high';
  x.translate(32+ox,16+oy);x.rotate(rot*Math.PI/2);
  const w=photo.naturalWidth*echelle,h=photo.naturalHeight*echelle;x.drawImage(photo,-w/2,-h/2,w,h);
  x.setTransform(1,0,0,1,0,0)}
function cadrer(mode){const b=bornes();echelle=mode==='entier'?b.mini:b.remplir;ox=oy=0;majZoom();dessinerCadrage()}
function zoomer(f){const avant=echelle;echelle*=f;limiter();ox*=echelle/avant;oy*=echelle/avant;majZoom();dessinerCadrage()}
$('zoomCadrage').oninput=()=>{if(!photo)return;const b=bornes(),avant=echelle;
  echelle=b.mini*Math.pow(b.maxi/b.mini,$('zoomCadrage').value/1000);ox*=echelle/avant;oy*=echelle/avant;dessinerCadrage()};
$('pivoter').onclick=()=>{if(!photo)return;rot=(rot+1)%4;cadrer('remplir')};
$('cadreRemplir').onclick=()=>{if(photo)cadrer('remplir')};$('cadreEntier').onclick=()=>{if(photo)cadrer('entier')};
{const t=$('toileImage'),doigts=new Map();let ecart=0;
  t.addEventListener('pointerdown',e=>{if(!photo)return;try{t.setPointerCapture(e.pointerId)}catch(x){}doigts.set(e.pointerId,{x:e.clientX,y:e.clientY});
    if(doigts.size===2){const[a,b]=[...doigts.values()];ecart=Math.hypot(a.x-b.x,a.y-b.y)}});
  t.addEventListener('pointermove',e=>{const p=doigts.get(e.pointerId);if(!p||!photo)return;
    if(doigts.size===1){const k=64/t.clientWidth;ox+=(e.clientX-p.x)*k;oy+=(e.clientY-p.y)*k;p.x=e.clientX;p.y=e.clientY;dessinerCadrage();return}
    p.x=e.clientX;p.y=e.clientY;const[a,b]=[...doigts.values()],d=Math.hypot(a.x-b.x,a.y-b.y);if(ecart>0&&d>0)zoomer(d/ecart);ecart=d});
  const lacher=e=>{doigts.delete(e.pointerId);ecart=0};
  t.addEventListener('pointerup',lacher);t.addEventListener('pointercancel',lacher);
  t.addEventListener('wheel',e=>{if(!photo)return;e.preventDefault();zoomer(e.deltaY<0?1.1:1/1.1)},{passive:false})}
$('fichierImage').onchange=async()=>{
  const fi=$('fichierImage').files[0];photo=gif=null;$('infoEnvoi').textContent='';if(!fi){$('apercu').hidden=true;return}
  $('apercu').hidden=false;
  if(/\.gif$/i.test(fi.name)||fi.type==='image/gif'){
    const o=new Uint8Array(await fi.slice(0,10).arrayBuffer());
    if(String.fromCharCode(o[0],o[1],o[2])!=='GIF'){$('infoEnvoi').textContent=t('Ce fichier n’est pas un vrai GIF.');$('apercu').hidden=true;return}
    const l=o[6]|o[7]<<8,h=o[8]|o[9]<<8;gif=fi;
    $('gifImage').src=URL.createObjectURL(fi);$('gifImage').hidden=false;$('toileImage').hidden=true;$('cadrage').hidden=true;
    $('nomImage').value=nomSur(fi.name,'.gif');
    $('infoEnvoi').textContent=(l===64&&h===32?t('GIF de 64x32 : parfait. '):f('Ce GIF fait {0}x{1} : l’écran n’en montrera que le centre (64x32). Mieux vaut le redimensionner avant. ',l,h))+
      ko(fi.size)+(fi.size>600*1024?t(' — trop gros (600 Ko au maximum)'):'');
  }else{
    const img=new Image();
    img.onload=()=>{photo=img;rot=0;$('gifImage').hidden=true;$('toileImage').hidden=false;$('cadrage').hidden=false;cadrer('remplir');
      $('infoEnvoi').textContent=f('Photo de {0}x{1} : déplacez, zoomez ou faites pivoter ; l’aperçu ci-dessus est exactement ce que montrera l’écran.',img.naturalWidth,img.naturalHeight)};
    img.onerror=()=>{$('infoEnvoi').textContent=t('Image illisible par le navigateur.');$('apercu').hidden=true};
    img.src=URL.createObjectURL(fi);$('nomImage').value=nomSur(fi.name,'.jpg');
  }
};
$('envoyerImage').onclick=async()=>{
  let nom=$('nomImage').value.trim(),blob;
  if(gif){blob=gif;nom=nomSur(nom,'.gif')}
  else if(photo){blob=await new Promise(r=>$('toileImage').toBlob(r,'image/jpeg',0.95));nom=nomSur(nom,'.jpg')}
  else return;
  if(/^dash/i.test(nom))nom='img-'+nom;
  if(blob.size>600*1024){notifier(t('Image trop grosse (600 Ko au maximum)'),true);return}
  if(nomsImages.includes(nom)&&!confirm(f('Une image « {0} » existe déjà : la remplacer ?',nom)))return;
  const fd=new FormData();fd.append('fichier',blob,nom);
  const xhr=new XMLHttpRequest();xhr.open('POST','/images/envoi');$('envoyerImage').disabled=true;
  xhr.upload.onprogress=e=>{if(e.lengthComputable)$('infoEnvoi').textContent=f('Envoi… {0} %',Math.round(100*e.loaded/e.total))};
  xhr.onload=async()=>{$('envoyerImage').disabled=false;let d={};try{d=JSON.parse(xhr.responseText)}catch(e){}
    if(d.ok){$('infoEnvoi').textContent='';$('apercu').hidden=true;$('fichierImage').value='';photo=gif=null;
      await chargerImages();afficherImage(d.nom)}
    else notifier(t('Refusé : ')+(trErr(d.erreur)||t('erreur inconnue')),true)};
  xhr.onerror=()=>{$('envoyerImage').disabled=false;notifier(t('Envoi impossible (appareil injoignable ?)'),true)};
  xhr.send(fd);
};

// ─── Mise à jour du firmware ───
$('installerFw').onclick=()=>{
  const fi=$('fichierFw').files[0];if(!fi){notifier(t('Choisissez d’abord un fichier .bin'),true);return}
  if(!/\.bin$/i.test(fi.name)){notifier(t('Il faut un fichier .bin'),true);return}
  if(!confirm(f('Installer « {0} » ? L’appareil va redémarrer.',fi.name)))return;
  const fd=new FormData();fd.append('firmware',fi,fi.name);
  const xhr=new XMLHttpRequest();xhr.open('POST','/update');$('installerFw').disabled=true;
  xhr.upload.onprogress=e=>{if(e.lengthComputable)$('infoFw').textContent=f('Envoi… {0} %',Math.round(100*e.loaded/e.total))};
  xhr.onload=()=>{
    if(!xhr.responseText.startsWith('SUCCESS')){$('installerFw').disabled=false;$('infoFw').textContent=t('Échec : ')+xhr.responseText;return}
    $('infoFw').textContent=t('Installé. Redémarrage de l’appareil…');
    const t0=Date.now(),attendre=async()=>{
      try{const v=await(await fetch('/v.json',{cache:'no-store'})).json();
        if(Date.now()-t0>8000){$('infoFw').textContent=f('De retour : {0}. Validation automatique dans 3 minutes environ.',v.v);setTimeout(()=>location.reload(),4000);return}}catch(e){}
      setTimeout(attendre,2000)};
    setTimeout(attendre,5000)};
  xhr.onerror=()=>{$('installerFw').disabled=false;$('infoFw').textContent=t('Envoi interrompu.')};
  xhr.send(fd);
};

// ─── Démarrage ───
// v1.10 : la langue d'abord (dictionnaire), puis l'onglet, les fuseaux et les réglages.
fetch('/reglages.json').then(r=>r.json()).then(async r=>{
  // v1.12 : première visite (rien d'enregistré) depuis un navigateur qui n'est pas en français → anglais
  if(r.langue!=='en'&&!/^fr/i.test(navigator.language||'fr'))try{
    const e=await(await fetch('/etat.json')).json();
    if(e.reglages_enregistres===false){const x=await(await fetch('/reglages',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({langue:'en'})})).json();if(x.ok)r=x.reglages}}catch(e){}
  await appliquerLangue(r.langue);$('lienYahoo').href=YAHOO()+'/';marquer(false);construire();
  ouvrir((location.hash||'#ecrans').slice(1));chargerFuseaux();remplir(r);REGLAGES_LUS=true;actualiserEtat()})
  .catch(()=>{construire();ouvrir((location.hash||'#ecrans').slice(1));chargerFuseaux();notifier(REGLAGES_NON_LUS,true)});
</script></body></html>)rawliteral";
