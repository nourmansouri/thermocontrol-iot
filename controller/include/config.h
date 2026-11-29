#ifndef CONFIG_H
#define CONFIG_H

#define CONFIG_FICHIER "data/config.txt"

/* Valeurs par defaut */
#define SEUIL_MIN_DEFAUT 18.0f
#define SEUIL_MAX_DEFAUT 30.0f
#define INTERVALLE_DEFAUT 5

/* Limites acceptees */
#define TEMP_LIMITE_BASSE (-40.0f)
#define TEMP_LIMITE_HAUTE 125.0f
#define INTERVALLE_MIN 2
#define INTERVALLE_MAX 3600

/* Codes de retour : 0 = succes, negatif = erreur */
#define CONFIG_OK 0
#define CONFIG_ERR_FICHIER (-1) /* ouverture ou ecriture impossible */
#define CONFIG_ERR_FORMAT (-2)  /* ligne mal formee ou cle manquante */
#define CONFIG_ERR_VALEURS (-3) /* valeurs hors limites ou incoherentes */
#define CONFIG_ERR_PARAM (-4)   /* pointeur NULL */

typedef struct {
    float seuil_min;
    float seuil_max;
    int intervalle_mesure; /* en secondes */
} Config;

/* Remplit config avec les valeurs par defaut. */
void config_defaut(Config *config);

/* Charge data/config.txt. En cas d'erreur, config contient les valeurs
   par defaut et un message explicatif est affiche. */
int charger_config(Config *config);

/* Valide puis ecrit la configuration dans data/config.txt. */
int sauvegarder_config(const Config *config);

/* Verifie la coherence des valeurs. */
int valider_config(const Config *config);

#endif