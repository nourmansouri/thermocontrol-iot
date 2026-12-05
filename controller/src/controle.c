
#include "controle.h"
#include <stdlib.h>
#include <limits.h>

/* Verification de la temperature */
int temperature_valide(float temperature)
{
    return temperature >= -50 && temperature <= 150;
}

/* Simulation entre 10 et 40 degres */
float simuler_temperature(void)
{
    return (float)(10 + rand() % 31);
}

/* Determination du niveau d'alerte */
NiveauAlerte evaluer_temperature(float temperature,
                                const Config *config)
{
    float ecart = 0;

    if (temperature < config->seuil_min)
        ecart = config->seuil_min - temperature;

    else if (temperature > config->seuil_max)
        ecart = temperature - config->seuil_max;

    if (ecart >= 5)
        return ALERTE_CRITIQUE;

    if (ecart >= 3)
        return ALERTE_MODEREE;

    if (ecart > 0)
        return AVERTISSEMENT;

    return NORMAL;
}

/* Gestion des alertes consecutives */
void traiter_temperature(float temperature,
                         const Config *config,
                         Etat *etat)
{
    if (!temperature_valide(temperature))
        return;

    Etat precedent = *etat;

    NiveauAlerte niveau =
        evaluer_temperature(temperature, config);

    if (niveau == NORMAL) {
        *etat = (Etat){0};
        return;
    }

    Direction direction = BASSE;

    if (temperature > config->seuil_max)
        direction = HAUTE;

    if (direction != etat->direction)
        *etat = (Etat){0};

    etat->direction = direction;
    etat->niveau = niveau;

    if (etat->compteur < INT_MAX)
        etat->compteur++;

    if (etat->compteur >= 3 ||
        niveau == ALERTE_CRITIQUE)
        etat->confirmee = 1;

    /* Detection d'un nouvel evenement */
    etat->nouvel_evenement = etat->confirmee &&
        (!precedent.confirmee ||
         precedent.niveau != niveau ||
         precedent.direction != direction);
}

/* Conversion du niveau en texte */
const char *niveau_texte(NiveauAlerte niveau)
{
    switch (niveau) {
        case AVERTISSEMENT:
            return "AVERTISSEMENT";

        case ALERTE_MODEREE:
            return "ALERTE_MODEREE";

        case ALERTE_CRITIQUE:
            return "ALERTE_CRITIQUE";

        default:
            return "NORMAL";
    }
}

/* Action virtuelle */
const char *action_texte(const Etat *etat)
{
    if (!etat->confirmee)
        return "AUCUNE_ACTION";

    if (etat->direction == HAUTE)
        return "REFROIDIR";

    return "CHAUFFER";
}

/* Etat de confirmation */
const char *confirmation_texte(const Etat *etat)
{
    if (etat->niveau == NORMAL)
        return "-";

    if (etat->confirmee)
        return "CONFIRMEE";

    return "en attente";
}
