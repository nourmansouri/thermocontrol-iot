#include <stdio.h>

#include "config.h"

static void afficher_config(const Config *c)
{
    printf("Configuration : min=%.1f max=%.1f intervalle=%d s\n",
           c->seuil_min, c->seuil_max, c->intervalle_mesure);
}

/* Usage : thermocontrol.exe            -> affiche la configuration
           thermocontrol.exe MIN MAX S  -> modifie et sauvegarde  */
int main(int argc, char *argv[])
{
    Config config;

    charger_config(&config);

    if (argc == 4) {
        Config nouvelle;

        if (sscanf(argv[1], "%f", &nouvelle.seuil_min) != 1 ||
            sscanf(argv[2], "%f", &nouvelle.seuil_max) != 1 ||
            sscanf(argv[3], "%d", &nouvelle.intervalle_mesure) != 1) {
            fprintf(stderr, "Arguments invalides.\n");
            return 1;
        }
        if (sauvegarder_config(&nouvelle) != CONFIG_OK) {
            fprintf(stderr, "Configuration refusee : rien n'a ete sauvegarde.\n");
            return 1;
        }
        config = nouvelle;
        printf("Configuration sauvegardee.\n");
    }

    afficher_config(&config);
    return 0;
}