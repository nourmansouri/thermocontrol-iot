#ifndef DECISION_H
#define DECISION_H

#include "config.h"

/* Marges d'ecart (en C) au-dela des seuils configures */
#define MARGE_NIVEAU_2 3.0f /* a partir de 3 C : alerte moderee */
#define MARGE_NIVEAU_3 5.0f /* a partir de 5 C : alerte critique */

/* Plage de mesures plausibles (au-dela : capteur defectueux ou donnee fausse) */
#define TEMP_MESURE_MIN (-50.0f)
#define TEMP_MESURE_MAX 150.0f

typedef enum {
    NORMAL,
    AVERTISSEMENT,
    ALERTE_MODEREE,
    ALERTE_CRITIQUE
} NiveauAlerte;

typedef enum {
    AUCUNE_ACTION,
    REFROIDIR,
    CHAUFFER
} Action;

typedef enum {
    DIRECTION_AUCUNE,
    DIRECTION_HAUTE, /* au-dessus de seuil_max */
    DIRECTION_BASSE  /* en dessous de seuil_min */
} Direction;

typedef struct {
    float temperature;
    float ecart;        /* depassement du seuil, toujours >= 0 */
    Direction direction;
    NiveauAlerte niveau;
    Action action;
} Decision;

/* 1 si la mesure est plausible, 0 sinon (NaN, hors de -50..150 C). */
int temperature_valide(float temperature);

/* Evalue une mesure par rapport aux seuils. Decision brute : la
   confirmation (alerts.c) et l'hysteresis viendront plus tard. */
Decision evaluer_temperature(float temperature, const Config *config);

/* Textes utilises par l'affichage et le journal. */
const char *niveau_texte(NiveauAlerte niveau);
const char *action_texte(Action action);
const char *direction_texte(Direction direction);

#endif