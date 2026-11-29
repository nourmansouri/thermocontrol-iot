#include <stdio.h>
#include <string.h>
#include <time.h>

#include "alerts.h"
#include "config.h"
#include "decision.h"
#include "logger.h"
#include "statistics.h"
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

/* Message d'alerte en phrase (rien si la temperature est normale). */
static void afficher_message(const Decision *d)
{
    const char *sens = (d->direction == DIRECTION_HAUTE) ? "trop haute" : "trop basse";

    if (d->niveau == AVERTISSEMENT) {
        printf("   -> AVERTISSEMENT : temperature %s (%.1f C d'ecart)\n", sens, d->ecart);
    } else if (d->niveau == ALERTE_MODEREE) {
        printf("   -> ALERTE MODEREE : temperature %s (%.1f C d'ecart)\n", sens, d->ecart);
    } else if (d->niveau == ALERTE_CRITIQUE) {
        printf("   -> ALERTE CRITIQUE : danger, action immediate (%.1f C d'ecart)\n", d->ecart);
    }
}

/* Une mesure : decision, suivi des alertes, affichage, journal. */
static void traiter_mesure(int numero, time_t instant, float temperature,
                           const Config *config, SuiviAlertes *suivi)
{
    Decision d;
    ResultatAlerte r;

    if (!temperature_valide(temperature)) {
        printf("Mesure %3d : %5.1f C | INVALIDE (ignoree)\n", numero, temperature);
        return;
    }

    d = evaluer_temperature(temperature, config);
    r = alertes_traiter(suivi, &d);

    printf("Mesure %3d : %5.1f C | %-15s | cpt=%d | %-10s | %s\n", numero, temperature,
           niveau_texte(d.niveau), r.compteur, etat_texte(&r), action_texte(r.action));
    afficher_message(&d);

    if (journal_ecrire(instant, temperature, &r) != 0) {
        fprintf(stderr, "Erreur : ecriture du journal impossible.\n");
    }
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

/* thermocontrol.exe sim MODE NOMBRE [TEMPERATURE]  (TEMPERATURE : mode fixe)
   Le temps est simule : chaque mesure est datee de "intervalle" secondes
   apres la precedente, sans attendre reellement. */
static int commande_sim(int argc, char *argv[], const Config *config)
{
    Simulateur sim;
    SuiviAlertes suivi;
    ModeSimulation mode;
    time_t debut = time(NULL);
    int nombre;
    int i;

    if (argc < 4 || sim_mode_depuis_texte(argv[2], &mode) != 0 ||
        sscanf(argv[3], "%d", &nombre) != 1 || nombre < 1 || nombre > 1000) {
        fprintf(stderr, "Usage : thermocontrol.exe sim MODE NOMBRE [TEMPERATURE]\n");
        fprintf(stderr, "Modes : aleatoire fixe\n");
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
        time_t instant = debut + (time_t)(i - 1) * config->intervalle_mesure;

        traiter_mesure(i, instant, simuler_temperature(&sim), config, &suivi);
    }
    return 0;
}

/* thermocontrol.exe rapport [AAAA-MM-JJ]  (aujourd'hui par defaut) */
static int commande_rapport(int argc, char *argv[], const Config *config)
{
    Statistiques stats;
    int jour;
    int code;

    if (argc >= 3) {
        int annee, mois, j;

        if (sscanf(argv[2], "%d-%d-%d", &annee, &mois, &j) != 3 ||
            mois < 1 || mois > 12 || j < 1 || j > 31) {
            fprintf(stderr, "Usage : thermocontrol.exe rapport [AAAA-MM-JJ]\n");
            return 1;
        }
        jour = annee * 10000 + mois * 100 + j;
    } else {
        time_t maintenant = time(NULL);
        struct tm *local = localtime(&maintenant);

        if (local == NULL) {
            return 1;
        }
        jour = (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday;
    }

    code = stats_calculer(jour, config->intervalle_mesure, &stats);
    if (code == STATS_ERR_FICHIER) {
        fprintf(stderr, "Journal introuvable : lance d'abord une simulation.\n");
        return 1;
    }
    if (code == STATS_AUCUNE_MESURE) {
        fprintf(stderr, "Aucune mesure pour cette date.\n");
        return 1;
    }

    rapport_ecrire(&stats, stdout);
    if (rapport_sauvegarder(&stats) != 0) {
        fprintf(stderr, "Erreur : ecriture du rapport impossible.\n");
        return 1;
    }
    printf("\nRapport enregistre dans %s\n", RAPPORT_FICHIER);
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

    if (argc >= 2 && strcmp(argv[1], "rapport") == 0) {
        return commande_rapport(argc, argv, &config);
    }

    afficher_config(&config);
    printf("Commandes : config MIN MAX SECONDES | sim MODE NOMBRE [TEMPERATURE] | rapport [AAAA-MM-JJ]\n");
    return 0;
}