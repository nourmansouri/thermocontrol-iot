#include "sensor_sim.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PAS_MAX 1.5f /* variation maximale entre deux mesures */
#define MARGE 8.0f   /* la temperature reste a moins de 8 C des seuils */

/* Nombre decimal aleatoire entre a et b. */
static float alea_entre(float a, float b)
{
    return a + (b - a) * ((float)rand() / (float)RAND_MAX);
}

void sim_init(Simulateur *sim, const Config *config, unsigned int graine)
{
    if (sim == NULL || config == NULL) {
        return;
    }
    srand(graine != 0 ? graine : (unsigned int)time(NULL));

    sim->mode = SIM_ALEATOIRE;
    sim->seuil_min = config->seuil_min;
    sim->seuil_max = config->seuil_max;
    sim->temperature_courante = (config->seuil_min + config->seuil_max) / 2.0f;
    sim->temperature_fixe = sim->temperature_courante;
}

void sim_definir_mode(Simulateur *sim, ModeSimulation mode)
{
    if (sim != NULL) {
        sim->mode = mode;
    }
}

void sim_definir_fixe(Simulateur *sim, float temperature)
{
    if (sim != NULL) {
        sim->temperature_fixe = temperature;
    }
}

float simuler_temperature(Simulateur *sim)
{
    float t;

    if (sim == NULL) {
        return 0.0f;
    }
    if (sim->mode == SIM_FIXE) {
        return sim->temperature_fixe;
    }

    /* Mode aleatoire : on part de la mesure precedente et on varie un peu. */
    t = sim->temperature_courante + alea_entre(-PAS_MAX, PAS_MAX);
    if (t < sim->seuil_min - MARGE) {
        t = sim->seuil_min - MARGE;
    }
    if (t > sim->seuil_max + MARGE) {
        t = sim->seuil_max + MARGE;
    }
    sim->temperature_courante = t;
    return t;
}

int sim_mode_depuis_texte(const char *texte, ModeSimulation *mode)
{
    if (texte == NULL || mode == NULL) {
        return -1;
    }
    if (strcmp(texte, "aleatoire") == 0) {
        *mode = SIM_ALEATOIRE;
        return 0;
    }
    if (strcmp(texte, "fixe") == 0) {
        *mode = SIM_FIXE;
        return 0;
    }
    return -1;
}