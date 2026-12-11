// Fête du jour (calendrier français usuel, type « calendrier des Postes »),
// pour l'écran Éphéméride (v1.7).
// Source : calendriers mensuels de calendriergratuit.fr (2026, et 2025/2027/2024
// pour les jours où une fête mobile — Pâques, Pentecôte, Rameaux… — remplaçait
// le prénom en 2026), relevés le 22/11/2026. Abréviations développées.
// Une entrée commençant par « * » est une fête ou un jour férié (pas de
// « Bonne fête » devant).
// Index : jour de l'année d'une année bissextile (29 février compris).
#pragma once

static const char *const FETES[366] = {
  // janvier
  "*Jour de l'An", "Basile", "Geneviève", "Odilon", "Édouard", "Mélaine", "Raymond", "Lucien", "Alix", "Guillaume",
  "Paulin", "Tatiana", "Yvette", "Nina", "Rémi", "Marcel", "Roseline", "Prisca", "Marius", "Sébastien",
  "Agnès", "Vincent", "Barnard", "François de Sales", "Conversion de Paul", "Paule", "Angèle", "Thomas d'Aquin",
  "Gildas", "Martine", "Marcelle",
  // février
  "Ella", "*Présentation du Seigneur", "Blaise", "Véronique", "Agathe", "Gaston", "Eugénie", "Jacqueline", "Apolline",
  "Arnaud", "*Notre-Dame de Lourdes", "Félix", "Béatrice", "Valentin", "Claude", "Julienne", "Alexis", "Bernadette",
  "Gabin", "Aimée", "Damien", "Isabelle", "Lazare", "Modeste", "Roméo", "Nestor", "Honorine", "Romain", "Auguste",
  // mars
  "Aubin", "Charles le Bon", "Guénolé", "Casimir", "Olive", "Colette", "Félicité", "Jean de Dieu", "Françoise",
  "Vivien", "Rosine", "Justine", "Rodrigue", "Mathilde", "Louise", "Bénédicte", "Patrice", "Cyrille", "Joseph",
  "Herbert", "Clémence", "Léa", "Victorien", "Catherine de Suède", "*Annonciation", "Larissa", "Habib", "Gontran",
  "Gwladys", "Amédée", "Benjamin",
  // avril
  "Hugues", "Sandrine", "Richard", "Isidore", "Irène", "Marcellin", "Jean-Baptiste de La Salle", "Julie", "Gautier",
  "Fulbert", "Stanislas", "Jules", "Ida", "Maxime", "Paterne", "Benoît-Joseph", "Anicet", "Parfait", "Emma",
  "Odette", "Anselme", "Alexandre", "Georges", "Fidèle", "Marc", "Alida", "Zita", "Valérie", "Catherine de Sienne",
  "Robert",
  // mai
  "*Fête du Travail", "Boris", "Philippe et Jacques", "Sylvain", "Judith", "Prudence", "Gisèle", "*Victoire 1945",
  "Pacôme", "Solange", "Estelle", "Achille", "Rolande", "Matthias", "Denise", "Honoré", "Pascal", "Éric", "Yves",
  "Bernardin", "Constantin", "Émile", "Didier", "Donatien", "Sophie", "Bérenger", "Augustin", "Germain", "Aymar",
  "Ferdinand", "*Visitation",
  // juin
  "Justin", "Blandine", "Kévin", "Clotilde", "Igor", "Norbert", "Gilbert", "Médard", "Diane", "Landry", "Barnabé",
  "Guy", "Antoine de Padoue", "Élisée", "Germaine", "Jean-François Régis", "Hervé", "Léonce", "Romuald", "Silvère",
  "Rodolphe", "Alban", "Audrey", "Jean-Baptiste", "Prosper", "Anthelme", "Fernand", "Irénée", "Pierre et Paul",
  "Martial",
  // juillet
  "Thierry", "Martinien", "Thomas", "Florent", "Antoine", "Mariette", "Raoul", "Thibault", "Amandine", "Ulrich",
  "Benoît", "Olivier", "Henri et Joël", "*Fête nationale", "Donald", "*Notre-Dame du Mont-Carmel", "Charlotte",
  "Frédéric", "Arsène", "Marina", "Victor", "Marie-Madeleine", "Brigitte", "Christine", "Jacques", "Anne et Joachim",
  "Nathalie", "Samson", "Marthe", "Juliette", "Ignace de Loyola",
  // août
  "Alphonse", "Julien Eymard", "Lydie", "Jean-Marie Vianney", "Abel", "*Transfiguration", "Gaétan", "Dominique",
  "Amour", "Laurent", "Claire", "Jeanne-Françoise de Chantal", "Hippolyte", "Évrard", "*Assomption", "Armel",
  "Hyacinthe", "Hélène", "Jean Eudes", "Bernard", "Christophe", "Fabrice", "Rose de Lima", "Barthélemy", "Louis",
  "Natacha", "Monique", "Augustin", "Sabine", "Fiacre", "Aristide",
  // septembre
  "Gilles", "Ingrid", "Grégoire", "Rosalie", "Raïssa", "Bertrand", "Reine", "*Nativité de Marie", "Alain", "Inès",
  "Adelphe", "Apollinaire", "Aimé", "*Croix glorieuse", "Roland", "Édith", "Renaud", "Nadège", "Émilie", "Davy",
  "Matthieu", "Maurice", "Constant", "Thècle", "Hermann", "Côme et Damien", "Vincent de Paul", "Venceslas",
  "Michel", "Jérôme",
  // octobre
  "Thérèse de l'Enfant-Jésus", "Léger", "Gérard", "François d'Assise", "Fleur", "Bruno", "Serge", "Pélagie", "Denis",
  "Ghislain", "Firmin", "Wilfried", "Géraud", "Juste", "Thérèse d'Avila", "Edwige", "Baudouin", "Luc", "René",
  "Adeline", "Céline", "Élodie", "Jean de Capistran", "Florentin", "Crépin", "Dimitri", "Émeline", "Jude",
  "Narcisse", "Bienvenue", "Quentin",
  // novembre
  "*Toussaint", "*Défunts", "Hubert", "Charles", "Sylvie", "Bertille", "Carine", "Geoffroy", "Théodore", "Léon",
  "*Armistice 1918", "Christian", "Brice", "Sidoine", "Albert", "Marguerite", "Élisabeth", "Aude", "Tanguy",
  "Edmond", "*Présentation de Marie", "Cécile", "Clément", "Flora", "Catherine", "Delphine", "Séverin",
  "Jacques de la Marche", "Saturnin", "André",
  // décembre
  "Florence", "Viviane", "François-Xavier", "Barbara", "Gérald", "Nicolas", "Ambroise", "*Immaculée Conception",
  "Pierre Fourier", "Romaric", "Daniel", "Corentin", "Lucie", "Odile", "Ninon", "Alice", "Gaël", "Gatien", "Urbain",
  "Théophile", "Pierre", "Françoise-Xavière", "Armand", "Adèle", "*Noël", "Étienne", "Jean", "*Saints Innocents",
  "David", "Roger", "Sylvestre",
};

// Fête d'une date (mois 1-12, jour 1-31).
const char *feteDuJour(int mois, int jour) {
  static const int DEBUT_MOIS[12] = {0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335};
  if (mois < 1 || mois > 12 || jour < 1 || jour > 31) return "";
  int i = DEBUT_MOIS[mois - 1] + jour - 1;
  return i < 366 ? FETES[i] : "";
}
