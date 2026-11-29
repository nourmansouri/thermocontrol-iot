#ifndef STATISTICS_H
#define STATISTICS_H

#include <stdio.h>

#include "decision.h"

#define RAPPORT_FICHIER "data/rapport_journalier.txt"

/* Codes de retour */
#define STATS_OK 0
#define STATS_ERR_FICHIER (-1)   /* journal introuvable */
#define STATS_AUCUNE_MESURE (-2) /* aucune mesure ce jour-la */

typedef struct {
    int jour;                          /* AAAAMMJJ, par exemple 20261129 */
    int mesures;                       /* nombre de mesures ce jour-la */
    float temp_min;
    float temp_max;
    float temp_moyenne;
    int alertes[ALERTE_CRITIQUE + 1];  /* [1] niveau 1, [2] niveau 2, [3] niveau 3 */
    int duree_alerte_s;                /* duree totale en alerte, en secondes */
} Statistiques;

/* Calcule les statistiques d'un jour a partir de data/journal.txt.
   intervalle = intervalle_mesure de la configuration (en secondes). */
int stats_calculer(int jour, int intervalle, Statistiques *stats);

/* Ecrit le rapport sur une sortie : stdout (ecran) ou un fichier. */
void rapport_ecrire(const Statistiques *stats, FILE *sortie);

/* Ecrit le rapport dans data/rapport_journalier.txt. Retourne 0 ou -1. */
int rapport_sauvegarder(const Statistiques *stats);

#endif