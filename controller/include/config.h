
#ifndef CONFIG_H
#define CONFIG_H

#define CONFIG_FICHIER "data/config.txt"
#define INTERVALLE_MIN 2
#define INTERVALLE_MAX 3600

typedef struct {
    float seuil_min;
    float seuil_max;
    int intervalle_mesure;
} Config;

int convertir_nombre(const char *texte, double *nombre);
int valider_config(const Config *config);
int charger_config(Config *config);
int sauvegarder_config(const Config *config);

#endif
