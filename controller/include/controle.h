
#ifndef CONTROLE_H
#define CONTROLE_H

#include "config.h"

typedef enum {
    NORMAL,
    AVERTISSEMENT,
    ALERTE_MODEREE,
    ALERTE_CRITIQUE
} NiveauAlerte;

typedef enum {
    AUCUNE,
    HAUTE,
    BASSE
} Direction;

typedef struct {
    NiveauAlerte niveau;
    Direction direction;
    int compteur;
    int confirmee;
    int nouvel_evenement;
} Etat;

int temperature_valide(float temperature);

float simuler_temperature(void);

NiveauAlerte evaluer_temperature(float temperature,
                                const Config *config);

void traiter_temperature(float temperature,
                         const Config *config,
                         Etat *etat);

const char *niveau_texte(NiveauAlerte niveau);

const char *confirmation_texte(const Etat *etat);

const char *action_texte(const Etat *etat);

#endif
