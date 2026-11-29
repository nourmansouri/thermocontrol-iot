#ifndef SENSOR_SIM_H
#define SENSOR_SIM_H

#include "config.h"

/* Marges des modes de simulation (en degres C). Elles correspondent aux
   marges d'alerte 3 C et 5 C prevues ; on les reliera a decision.h plus tard. */
#define SIM_DEPASSEMENT_MIN 0.5f
#define SIM_DEPASSEMENT_MAX 4.9f
#define SIM_CRITIQUE_MIN 5.0f
#define SIM_CRITIQUE_MAX 10.0f

typedef enum {
    SIM_ALEATOIRE,
    SIM_NORMAL,
    SIM_DEPASSEMENT,
    SIM_CRITIQUE,
    SIM_FIXE
} ModeSimulation;

typedef struct {
    ModeSimulation mode;
    float seuil_min;
    float seuil_max;
    float temperature_courante; /* memoire du mode aleatoire */
    float temperature_fixe;     /* valeur du mode fixe */
} Simulateur;

/* Initialise le simulateur avec les seuils de config.
   graine = 0 : graine tiree de l'heure ; sinon sequence reproductible. */
void sim_init(Simulateur *sim, const Config *config, unsigned int graine);

void sim_definir_mode(Simulateur *sim, ModeSimulation mode);
void sim_definir_fixe(Simulateur *sim, float temperature);

/* Retourne la prochaine temperature simulee selon le mode courant. */
float simuler_temperature(Simulateur *sim);

/* Convertit "aleatoire", "normal"... en mode. Retourne 0 ou -1 si inconnu. */
int sim_mode_depuis_texte(const char *texte, ModeSimulation *mode);

#endif