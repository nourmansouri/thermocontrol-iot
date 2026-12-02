#include "config.h"
#include <stdio.h>
#include <stdlib.h>

int valider_config(const Config *config)
{
    if (config == NULL)
        return CONFIG_ERREUR;

    if (config->seuil_min >= -40.0f &&
        config->seuil_min < config->seuil_max &&
        config->seuil_max <= 125.0f &&
        config->intervalle_mesure >= INTERVALLE_MIN &&
        config->intervalle_mesure <= INTERVALLE_MAX)
        return CONFIG_OK;

    return CONFIG_ERREUR;
}

int charger_config(Config *config)
{
    if (config == NULL)
        return CONFIG_ERREUR;

    *config = (Config){18.0f, 30.0f, 5};

    FILE *fichier = fopen(CONFIG_FICHIER, "r");

    if (fichier == NULL) {
        printf("Configuration introuvable : valeurs par defaut.\n");
        return CONFIG_ERREUR;
    }

    char min[32], max[32], intervalle[32], extra;

    int n = fscanf(fichier,
                   " seuil_min= %31s seuil_max= %31s intervalle_mesure= %31s %c",
                   min, max, intervalle, &extra);

    int erreur = ferror(fichier);
    fclose(fichier);

    if (n == 3 && !erreur) {
        Config lue;
        char *fin_min, *fin_max, *fin_intervalle;

        lue.seuil_min = strtof(min, &fin_min);
        lue.seuil_max = strtof(max, &fin_max);

        long secondes = strtol(intervalle, &fin_intervalle, 10);

        if (*fin_min == '\0' && *fin_max == '\0' &&
            *fin_intervalle == '\0' &&
            secondes >= INTERVALLE_MIN &&
            secondes <= INTERVALLE_MAX) {

            lue.intervalle_mesure = (int)secondes;

            if (valider_config(&lue) == CONFIG_OK) {
                *config = lue;
                return CONFIG_OK;
            }
        }
    }

    printf("Configuration invalide : valeurs par defaut.\n");
    return CONFIG_ERREUR;
}

int sauvegarder_config(const Config *config)
{
    if (valider_config(config) != CONFIG_OK)
        return CONFIG_ERREUR;

    FILE *fichier = fopen(CONFIG_FICHIER, "w");

    if (fichier == NULL)
        return CONFIG_ERREUR;

    int resultat = fprintf(fichier,
                          "seuil_min=%.9g\nseuil_max=%.9g\nintervalle_mesure=%d\n",
                          config->seuil_min,
                          config->seuil_max,
                          config->intervalle_mesure);

    int fermeture = fclose(fichier);

    if (resultat < 0 || fermeture != 0)
        return CONFIG_ERREUR;

    return CONFIG_OK;
}