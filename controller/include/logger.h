#ifndef LOGGER_H
#define LOGGER_H

#include <stddef.h>
#include <time.h>

#include "alerts.h"

#define JOURNAL_FICHIER "data/journal.txt"

/* Ajoute une ligne au journal :
   date heure | temperature | niveau | confirmee | action
   Retourne 0, ou -1 si l'ecriture est impossible. */
int journal_ecrire(time_t instant, float temperature, const ResultatAlerte *resultat);

#endif