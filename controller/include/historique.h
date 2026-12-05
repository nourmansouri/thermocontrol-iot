
#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#include <stdio.h>
#include <time.h>
#include "controle.h"

#define JOURNAL_FICHIER "data/journal.txt"
#define RAPPORT_FICHIER "data/rapport_journalier.txt"
#define DASHBOARD_FICHIER "data/dashboard.html"

#define REEL 'R'
#define SIMULATION 'S'

typedef struct {
    int jour;
    int mesures;
    float temp_min;
    float temp_max;
    double temp_moyenne;
    int alertes[4];
    long long duree_alerte_s;
} Statistiques;

int jour_actuel(void);

int journal_ecrire(time_t instant, float t,
                   const Etat *etat, int intervalle,
                   char source);

int stats_calculer(int jour, char source,
                   Statistiques *s);

void rapport_ecrire(const Statistiques *s,
                    char source, FILE *f);

int rapport_sauvegarder(void);

int dashboard_ecrire(const Config *c, float t,
                     const Etat *etat,
                     const Statistiques *s,
                     char source, int connecte);

#endif
