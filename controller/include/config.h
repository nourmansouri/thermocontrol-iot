#ifndef CONFIG_H
#define CONFIG_H

#define CONFIG_FICHIER "data/config.txt"
#define CONFIG_OK 0
#define CONFIG_ERREUR (-1)
#define INTERVALLE_MIN 2
#define INTERVALLE_MAX 3600

typedef struct {
    float seuil_min;
    float seuil_max;
    int intervalle_mesure;
} Config;

int valider_config(const Config *config);
int charger_config(Config *config);
int sauvegarder_config(const Config *config);

#endif