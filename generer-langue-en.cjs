// Transforme langue-en.json (dictionnaire français → anglais de la page web,
// modifiable à la main) en langue-en.h, servi par l'appareil sur /langue-en.json.
// À relancer après chaque modification du dictionnaire, AVANT de compiler :
//   node generer-langue-en.cjs
const fs = require('node:fs');
const path = require('node:path');

const source = path.join(__dirname, 'langue-en.json');
const dico = JSON.parse(fs.readFileSync(source, 'utf8'));  // erreur claire si le JSON est mal formé
const problemes = [];
for (const [fr, en] of Object.entries(dico)) {
  if (typeof en !== 'string' || !en.trim()) problemes.push(`traduction vide : « ${fr} »`);
  if (fr !== fr.replace(/\s+/g, ' ').trim()) problemes.push(`clé avec espaces en trop : « ${fr} »`);
  const a = (fr.match(/\{\d\}/g) || []).sort().join(), b = (en.match(/\{\d\}/g) || []).sort().join();
  if (a !== b) problemes.push(`{0}, {1}… différents : « ${fr} »`);
}
const json = JSON.stringify(dico);
if (json.includes(')rawliteral')) problemes.push('le texte contient « )rawliteral »');
if (problemes.length) { console.error(problemes.join('\n')); process.exit(1); }

const h = `// FICHIER PRODUIT par generer-langue-en.cjs à partir de langue-en.json : ne pas
// le modifier à la main. Dictionnaire français → anglais de la page web (v1.10),
// servi sur /langue-en.json ; la page ne le charge que si la langue est l'anglais.
#pragma once
static const char LANGUE_EN[] PROGMEM = R"rawliteral(${json})rawliteral";
`;
fs.writeFileSync(path.join(__dirname, 'langue-en.h'), h);
console.log(`langue-en.h : ${Object.keys(dico).length} textes, ${Buffer.byteLength(json)} octets`);
