#include "sensor_sim.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PAS_ALEATOIRE_MAX 1.5f /* variation max entre deux mesures */
#define MARGE_ALEATOIRE 8.0f   /* le mode aleatoire sort des seuils d'au plus 8 C */
#define MARGE_NORMAL 0.5f      /* le mode normal reste a 0.5 C des seuils */

/* Nombre decimal aleatoire entre a et b. */
static float alea_entre(float a, float b)
{
    return a + (b - a) * ((float)rand() / (float)RAND_MAX);
}

/* Valeur situee a un ecart choisi au-dessus de seuil_max ou en dessous de
   seuil_min (direction tiree au hasard). */
static float hors_seuils(const Simulateur *sim, float ecart_min, float ecart_max)
{
    float ecart = alea_entre(ecart_min, ecart_max);

    if (rand() % 2 == 0) {
        return sim->seuil_max + ecart;
    }
    return sim->seuil_min - ecart;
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
    float basse;
    float haute;

    if (sim == NULL) {
        return 0.0f;
    }
    t = sim->temperature_courante;

    switch (sim->mode) {
    case SIM_FIXE:
        t = sim->temperature_fixe;
        break;
    case SIM_NORMAL:
        t = alea_entre(sim->seuil_min + MARGE_NORMAL, sim->seuil_max - MARGE_NORMAL);
        break;
    case SIM_DEPASSEMENT:
        t = hors_seuils(sim, SIM_DEPASSEMENT_MIN, SIM_DEPASSEMENT_MAX);
        break;
    case SIM_CRITIQUE:
        t = hors_seuils(sim, SIM_CRITIQUE_MIN, SIM_CRITIQUE_MAX);
        break;
    case SIM_ALEATOIRE:
        basse = sim->seuil_min - MARGE_ALEATOIRE;
        haute = sim->seuil_max + MARGE_ALEATOIRE;
        t = sim->temperature_courante + alea_entre(-PAS_ALEATOIRE_MAX, PAS_ALEATOIRE_MAX);
        if (t < basse) {
            t = basse;
        }
        if (t > haute) {
            t = haute;
        }
        sim->temperature_courante = t; /* on memorise pour la mesure suivante */
        break;
    }
    return t;
}

int sim_mode_depuis_texte(const char *texte, ModeSimulation *mode)
{
    static const struct {
        const char *nom;
        ModeSimulation mode;
    } table[] = {
        {"aleatoire", SIM_ALEATOIRE},
        {"normal", SIM_NORMAL},
        {"depassement", SIM_DEPASSEMENT},
        {"critique", SIM_CRITIQUE},
        {"fixe", SIM_FIXE},
    };
    size_t i;

    if (texte == NULL || mode == NULL) {
        return -1;
    }
    for (i = 0; i < sizeof table / sizeof table[0]; i++) {
        if (strcmp(texte, table[i].nom) == 0) {
            *mode = table[i].mode;
            return 0;
        }
    }
    return -1;
}