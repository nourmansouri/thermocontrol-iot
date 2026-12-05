
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

/* Conversion et verification d'un nombre */
int convertir_nombre(const char *texte, double *nombre)
{
    char *fin;
    double valeur = strtod(texte, &fin);

    if (fin == texte || !isfinite(valeur))
        return 0;

    while (isspace((unsigned char)*fin))
        fin++;

    if (*fin != '\0')
        return 0;

    *nombre = valeur;

    return 1;
}

/* Verification de la configuration */
int valider_config(const Config *config)
{
    return config->seuil_min >= -40 &&
           config->seuil_max <= 125 &&
           config->seuil_min < config->seuil_max &&
           config->intervalle_mesure >= INTERVALLE_MIN &&
           config->intervalle_mesure <= INTERVALLE_MAX;
}

/* Chargement depuis config.txt */
int charger_config(Config *config)
{
    *config = (Config){18, 30, 5};

    FILE *f = fopen(CONFIG_FICHIER, "r");

    if (!f)
        return 0;

    char min[32], max[32], intervalle[32], extra;

    int lus = fscanf(f,
        " seuil_min= %31s seuil_max= %31s intervalle_mesure= %31s %c",
        min, max, intervalle, &extra);

    int erreur = ferror(f);

    fclose(f);

    double a, b, n;

    if (erreur || lus != 3 ||
        !convertir_nombre(min, &a) ||
        !convertir_nombre(max, &b) ||
        !convertir_nombre(intervalle, &n))
        return 0;

    if (a < -40 || a > 125 ||
        b < -40 || b > 125 ||
        n < INTERVALLE_MIN ||
        n > INTERVALLE_MAX ||
        n != (int)n)
        return 0;

    Config lue = {(float)a, (float)b, (int)n};

    if (!valider_config(&lue))
        return 0;

    *config = lue;

    return 1;
}

/* Sauvegarde dans config.txt */
int sauvegarder_config(const Config *config)
{
    if (!valider_config(config))
        return 0;

    FILE *f = fopen(CONFIG_FICHIER, "w");

    if (!f)
        return 0;

    int resultat = fprintf(f,
        "seuil_min=%.9g\nseuil_max=%.9g\nintervalle_mesure=%d\n",
        config->seuil_min,
        config->seuil_max,
        config->intervalle_mesure);

    return fclose(f) == 0 && resultat >= 0;
}
