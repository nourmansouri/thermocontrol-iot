#ifndef SENSOR_SIM_H
#define SENSOR_SIM_H

#include "config.h"

typedef enum {
    SIM_ALEATOIRE, /* la temperature evolue doucement au hasard */
    SIM_FIXE       /* toujours la meme temperature, choisie par l'utilisateur */
} ModeSimulation;

typedef struct {
    ModeSimulation mode;
    float seuil_min;
    float seuil_max;
    float temperature_courante; /* memoire du mode aleatoire */
    float temperature_fixe;     /* valeur du mode fixe */
} Simulateur;

/* graine = 0 : graine tiree de l'heure ; sinon sequence reproductible. */
void sim_init(Simulateur *sim, const Config *config, unsigned int graine);

void sim_definir_mode(Simulateur *sim, ModeSimulation mode);
void sim_definir_fixe(Simulateur *sim, float temperature);

/* Retourne la prochaine temperature simulee selon le mode courant. */
float simuler_temperature(Simulateur *sim);

/* Convertit "aleatoire" ou "fixe" en mode. Retourne 0, ou -1 si inconnu. */
int sim_mode_depuis_texte(const char *texte, ModeSimulation *mode);

#endif