#include "decision.h"
#include <stddef.h>

static NiveauAlerte niveau_depuis_ecart(float ecart)
{
    if (ecart >= MARGE_NIVEAU_3) {
        return ALERTE_CRITIQUE;
    }
    if (ecart >= MARGE_NIVEAU_2) {
        return ALERTE_MODEREE;
    }
    if (ecart > 0.0f) {
        return AVERTISSEMENT;
    }
    return NORMAL;
}

int temperature_valide(float temperature)
{
    /* Pour NaN, les deux comparaisons sont fausses : on retourne bien 0. */
    return temperature >= TEMP_MESURE_MIN && temperature <= TEMP_MESURE_MAX;
}

Decision evaluer_temperature(float temperature, const Config *config)
{
    Decision d;

    d.temperature = temperature;
    d.ecart = 0.0f;
    d.direction = DIRECTION_AUCUNE;
    d.niveau = NORMAL;
    d.action = AUCUNE_ACTION;

    if (config == NULL) { /* erreur de programmation : decision neutre */
        return d;
    }

    if (temperature > config->seuil_max) {
        d.direction = DIRECTION_HAUTE;
        d.ecart = temperature - config->seuil_max;
        d.action = REFROIDIR;
    } else if (temperature < config->seuil_min) {
        d.direction = DIRECTION_BASSE;
        d.ecart = config->seuil_min - temperature;
        d.action = CHAUFFER;
    }

    d.niveau = niveau_depuis_ecart(d.ecart);
    return d;
}

const char *niveau_texte(NiveauAlerte niveau)
{
    switch (niveau) {
    case NORMAL:          return "NORMAL";
    case AVERTISSEMENT:   return "AVERTISSEMENT";
    case ALERTE_MODEREE:  return "ALERTE_MODEREE";
    case ALERTE_CRITIQUE: return "ALERTE_CRITIQUE";
    }
    return "INCONNU";
}

const char *action_texte(Action action)
{
    switch (action) {
    case AUCUNE_ACTION: return "AUCUNE_ACTION";
    case REFROIDIR:     return "REFROIDIR";
    case CHAUFFER:      return "CHAUFFER";
    }
    return "INCONNU";
}

const char *direction_texte(Direction direction)
{
    switch (direction) {
    case DIRECTION_AUCUNE: return "AUCUNE";
    case DIRECTION_HAUTE:  return "HAUTE";
    case DIRECTION_BASSE:  return "BASSE";
    }
    return "INCONNU";
}