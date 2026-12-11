// Page de configuration du WiFi (v1.12), en français et en anglais : servie
// sur le point d'accès « Pixel-XXXX » (le téléphone l'ouvre tout seul) et
// toujours disponible à l'adresse /installation.
#pragma once

static const char PAGE_INSTALLATION[] PROGMEM = R"PAGE(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pixel Display — WiFi</title><style>
:root{color-scheme:dark}
body{font-family:system-ui,sans-serif;background:#14161a;color:#e8eaed;max-width:520px;margin:0 auto;padding:16px}
h1{color:#00c8ff;font-size:22px;margin:4px 0 8px}p{line-height:1.45}.aide{color:#9aa0a6;font-size:14px}
button,select{background:#262a32;color:#e8eaed;border:1px solid #333944;border-radius:8px;padding:10px 14px;font-size:15px;cursor:pointer}
button.p{background:#0091bd;border-color:#0091bd;width:100%;margin-top:16px;font-weight:600}button:disabled{opacity:.5}
input[type=text],input[type=password]{width:100%;box-sizing:border-box;background:#0d0f12;color:#e8eaed;border:1px solid #333944;border-radius:8px;padding:11px;font-size:16px;margin-top:4px}
label{display:block;margin-top:14px;font-size:14px}.case{display:flex;gap:8px;align-items:center}
.res{display:flex;justify-content:space-between;gap:8px;width:100%;text-align:left;margin-top:6px}.res.sel{border-color:#00c8ff;background:#1d2a33}
#langue{float:right;padding:6px 8px}.alerte{color:#ffb74d}.ok{color:#5bd16f}a{color:#00c8ff}
</style></head><body>
<select id="langue" aria-label="Langue / Language"><option value="fr">Français</option><option value="en">English</option></select>
<h1>Pixel Display</h1>
<p data-t="intro"></p>
<p id="echec" class="alerte"></p>
<button id="chercher" data-t="chercher"></button>
<div id="liste"></div>
<label><span data-t="ssid"></span><input type="text" id="ssid" maxlength="32" autocomplete="off" autocapitalize="none" spellcheck="false"></label>
<label><span data-t="mdp"></span><input type="password" id="mdp" maxlength="63" autocomplete="new-password"></label>
<label class="case"><input type="checkbox" id="voir"><span data-t="voir"></span></label>
<button class="p" id="ok" data-t="enregistrer"></button>
<p id="info" class="aide"></p>
<p class="aide"><span data-t="autres"></span> <a href="/secours">/secours</a></p>
<script>
const $=i=>document.getElementById(i);
const TX={
fr:{intro:"Choisissez le WiFi de votre box (2,4 GHz) et saisissez son mot de passe. L’écran redémarrera et s’y connectera.",
chercher:"Rechercher les réseaux",recherche:"Recherche des réseaux…",aucun:"Aucun réseau trouvé : réessayez, ou saisissez son nom ci-dessous.",
ssid:"Nom du réseau (SSID)",mdp:"Mot de passe",voir:"Afficher le mot de passe",enregistrer:"Enregistrer et redémarrer",
vide:"Choisissez ou saisissez un réseau.",court:"Le mot de passe fait au moins 8 caractères (laissez vide pour un réseau ouvert).",
fini:"C’est enregistré. L’écran redémarre et se connecte à « {0} ». Remettez ce téléphone sur votre WiFi habituel : l’adresse de la page de réglages défilera sur l’écran.",
echec:"Au dernier démarrage, le réseau « {0} » n’a pas répondu : vérifiez le mot de passe.",
erreur:"Échec : ",autres:"Mise à jour du firmware et état de l’appareil :"},
en:{intro:"Choose your home WiFi (2.4 GHz) and enter its password. The display will restart and connect to it.",
chercher:"Search for networks",recherche:"Searching for networks…",aucun:"No network found: try again, or type its name below.",
ssid:"Network name (SSID)",mdp:"Password",voir:"Show password",enregistrer:"Save and restart",
vide:"Choose or type a network.",court:"The password has at least 8 characters (leave it empty for an open network).",
fini:"Saved. The display restarts and connects to “{0}”. Put this phone back on your usual WiFi: the settings page address will scroll on the display.",
echec:"At the last start, the network “{0}” did not answer: check the password.",
erreur:"Failed: ",autres:"Firmware update and device status:"}};
let L=/^fr/i.test(navigator.language||'')?'fr':'en',langueChoisie=false,enregistres=true,echecSsid='';
const t=(k,...a)=>TX[L][k].replace(/\{(\d)\}/g,(_,i)=>a[i]);
function langue(){document.documentElement.lang=L;$('langue').value=L;
  document.querySelectorAll('[data-t]').forEach(n=>n.textContent=t(n.dataset.t));
  $('echec').textContent=echecSsid?t('echec',echecSsid):''}
$('langue').onchange=()=>{L=$('langue').value;langueChoisie=true;langue()};
const info=(m,err)=>{$('info').textContent=m;$('info').className=err?'alerte':'aide'};
const barres=r=>r>-55?'▂▄▆█':r>-67?'▂▄▆':r>-78?'▂▄':'▂';
const pause=ms=>new Promise(s=>setTimeout(s,ms));
async function chercher(){
  const l=$('liste');l.textContent=t('recherche');$('chercher').disabled=true;
  let nouvelle=true,reseaux=null;
  for(let i=0;i<40&&!reseaux;i++){
    try{const r=await(await fetch('/wifi/recherche'+(nouvelle?'?nouvelle=1':''))).json();nouvelle=false;if(r.etat==='fini')reseaux=r.reseaux}catch(e){}
    if(!reseaux)await pause(700)}
  $('chercher').disabled=false;l.textContent='';
  if(!reseaux||!reseaux.length){l.textContent=t('aucun');return}
  reseaux.sort((a,b)=>b.rssi-a.rssi).forEach(r=>{
    const b=document.createElement('button'),n=document.createElement('span'),s=document.createElement('span');
    b.className='res';n.textContent=r.ssid+(r.securise?' 🔒':'');s.textContent=barres(r.rssi);b.append(n,s);
    b.onclick=()=>{$('ssid').value=r.ssid;l.querySelectorAll('.res').forEach(x=>x.classList.remove('sel'));b.classList.add('sel');$('mdp').focus()};
    l.append(b)})}
$('chercher').onclick=chercher;
$('voir').onchange=()=>{$('mdp').type=$('voir').checked?'text':'password'};
const poster=async(u,o)=>{const r=await(await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)})).json();
  if(!r.ok)throw new Error(r.erreur||'?');return r};
$('ok').onclick=async()=>{
  const s=$('ssid').value.trim(),m=$('mdp').value;
  if(!s){info(t('vide'),1);return}
  if(m&&m.length<8){info(t('court'),1);return}
  $('ok').disabled=true;
  try{
    if(!enregistres||langueChoisie)await poster('/reglages',{langue:L});  // langue de l'écran
    await poster('/wifi',{ssid:s,mdp:m});
    info(t('fini',s))}
  catch(e){$('ok').disabled=false;info(t('erreur')+e.message,1)}};
fetch('/etat.json').then(r=>r.json()).then(e=>{echecSsid=e.wifi_echec||'';enregistres=e.reglages_enregistres!==false;langue()}).catch(()=>{});
langue();chercher();
</script></body></html>)PAGE";
