#include <stdio.h>
#include <string.h>

#include "alerts.h"
#include "config.h"
#include "decision.h"
#include "sensor_sim.h"

static void afficher_config(const Config *c)
{
    printf("Configuration : min=%.1f max=%.1f intervalle=%d s\n",
           c->seuil_min, c->seuil_max, c->intervalle_mesure);
}

static const char *etat_texte(const ResultatAlerte *r)
{
    if (r->decision.niveau == NORMAL) {
        return "-";
    }
    return r->confirmee ? "CONFIRMEE" : "en attente";
}

/* Evalue une mesure, met a jour le suivi des alertes et affiche une ligne. */
static void traiter_mesure(int numero, float temperature, const Config *config,
                           SuiviAlertes *suivi)
{
    Decision d;
    ResultatAlerte r;

    if (!temperature_valide(temperature)) {
        printf("Mesure %3d : %5.1f C | INVALIDE (ignoree)\n", numero, temperature);
        return;
    }
    d = evaluer_temperature(temperature, config);
    r = alertes_traiter(suivi, &d);
    printf("Mesure %3d : %5.1f C | %-15s | %-6s | cpt=%d | %-10s | %s\n", numero,
           temperature, niveau_texte(d.niveau), direction_texte(d.direction), r.compteur,
           etat_texte(&r), action_texte(r.action));
}

/* thermocontrol.exe config MIN MAX SECONDES */
static int commande_config(int argc, char *argv[], Config *config)
{
    Config nouvelle;

    if (argc != 5 ||
        sscanf(argv[2], "%f", &nouvelle.seuil_min) != 1 ||
        sscanf(argv[3], "%f", &nouvelle.seuil_max) != 1 ||
        sscanf(argv[4], "%d", &nouvelle.intervalle_mesure) != 1) {
        fprintf(stderr, "Usage : thermocontrol.exe config MIN MAX SECONDES\n");
        return 1;
    }
    if (sauvegarder_config(&nouvelle) != CONFIG_OK) {
        fprintf(stderr, "Configuration refusee : rien n'a ete sauvegarde.\n");
        return 1;
    }
    *config = nouvelle;
    printf("Configuration sauvegardee.\n");
    afficher_config(config);
    return 0;
}

/* thermocontrol.exe sim MODE NOMBRE [TEMPERATURE]  (TEMPERATURE : mode fixe) */
static int commande_sim(int argc, char *argv[], const Config *config)
{
    Simulateur sim;
    SuiviAlertes suivi;
    ModeSimulation mode;
    int nombre;
    int i;

    if (argc < 4 || sim_mode_depuis_texte(argv[2], &mode) != 0 ||
        sscanf(argv[3], "%d", &nombre) != 1 || nombre < 1 || nombre > 1000) {
        fprintf(stderr, "Usage : thermocontrol.exe sim MODE NOMBRE [TEMPERATURE]\n");
        fprintf(stderr, "Modes : aleatoire normal depassement critique fixe\n");
        return 1;
    }

    sim_init(&sim, config, 0);
    sim_definir_mode(&sim, mode);
    alertes_init(&suivi);

    if (mode == SIM_FIXE) {
        float fixe;

        if (argc < 5 || sscanf(argv[4], "%f", &fixe) != 1) {
            fprintf(stderr, "Le mode fixe demande une temperature.\n");
            return 1;
        }
        sim_definir_fixe(&sim, fixe);
    }

    afficher_config(config);
    for (i = 1; i <= nombre; i++) {
        traiter_mesure(i, simuler_temperature(&sim), config, &suivi);
    }
    return 0;
}

/* thermocontrol.exe serie T1 T2 T3 ...  (suite de mesures choisies, pour tester) */
static int commande_serie(int argc, char *argv[], const Config *config)
{
    SuiviAlertes suivi;
    int i;

    if (argc < 3) {
        fprintf(stderr, "Usage : thermocontrol.exe serie T1 T2 T3 ...\n");
        return 1;
    }

    alertes_init(&suivi);
    afficher_config(config);
    for (i = 2; i < argc; i++) {
        float temperature;

        if (sscanf(argv[i], "%f", &temperature) != 1) {
            fprintf(stderr, "Temperature invalide : %s\n", argv[i]);
            return 1;
        }
        traiter_mesure(i - 1, temperature, config, &suivi);
    }
    return 0;
}

/* thermocontrol.exe decide TEMPERATURE  (decision brute, sans confirmation) */
static int commande_decide(int argc, char *argv[], const Config *config)
{
    float temperature;
    Decision d;

    if (argc != 3 || sscanf(argv[2], "%f", &temperature) != 1) {
        fprintf(stderr, "Usage : thermocontrol.exe decide TEMPERATURE\n");
        return 1;
    }
    if (!temperature_valide(temperature)) {
        fprintf(stderr, "Temperature impossible (hors de %.0f..%.0f C).\n",
                TEMP_MESURE_MIN, TEMP_MESURE_MAX);
        return 1;
    }

    d = evaluer_temperature(temperature, config);
    afficher_config(config);
    printf("Temperature : %.1f C\n", d.temperature);
    printf("Ecart       : %.1f C (%s)\n", d.ecart, direction_texte(d.direction));
    printf("Niveau      : %s\n", niveau_texte(d.niveau));
    printf("Action      : %s\n", action_texte(d.action));
    return 0;
}

int main(int argc, char *argv[])
{
    Config config;

    charger_config(&config);

    if (argc >= 2 && strcmp(argv[1], "config") == 0) {
        return commande_config(argc, argv, &config);
    }
    if (argc >= 2 && strcmp(argv[1], "sim") == 0) {
        return commande_sim(argc, argv, &config);
    }
    if (argc >= 2 && strcmp(argv[1], "serie") == 0) {
        return commande_serie(argc, argv, &config);
    }
    if (argc >= 2 && strcmp(argv[1], "decide") == 0) {
        return commande_decide(argc, argv, &config);
    }

    afficher_config(&config);
    return 0;
}