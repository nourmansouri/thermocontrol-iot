#ifndef ALERTS_H
#define ALERTS_H

#include "decision.h"

/* Nombre de mesures anormales consecutives (meme direction) pour confirmer
   une alerte non critique. */
#define ALERTES_CONFIRMATION 3

/* Memoire entre deux mesures : on en a besoin pour compter. */
typedef struct {
    Direction direction; /* direction de la serie en cours */
    int compteur;        /* mesures anormales consecutives */
    int confirmee;       /* 1 si la serie en cours est confirmee */
} SuiviAlertes;

typedef struct {
    Decision decision; /* decision brute du moteur */
    int compteur;
    int confirmee;
    Action action;     /* action effective : AUCUNE_ACTION tant que non confirmee */
} ResultatAlerte;

void alertes_init(SuiviAlertes *suivi);

/* Traite une decision : met a jour le suivi et retourne le resultat. */
ResultatAlerte alertes_traiter(SuiviAlertes *suivi, const Decision *decision);

#endif