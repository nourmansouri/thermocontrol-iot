#include <stdio.h>
#include <string.h>
#include <time.h>

#include "alerts.h"
#include "config.h"
#include "decision.h"
#include "logger.h"
#include "sensor_sim.h"
#include "statistics.h"

/* ---------- Saisie au clavier ---------- */

/* Lit une ligne tapee, sans le retour a la ligne. Retourne 0, ou -1 si l'entree est fermee. */
static int lire_ligne(char *tampon, size_t taille)
{
    fflush(stdout);
    if (fgets(tampon, (int)taille, stdin) == NULL) {
        return -1;
    }
    tampon[strcspn(tampon, "\r\n")] = '\0';
    return 0;
}

/* Pose une question. Entree seule garde la valeur entre crochets.
   Retourne 0, ou -1 si ce qui est tape n'est pas un nombre. */
static int demander_nombre(const char *question, float *valeur)
{
    char ligne[64];
    float lu;

    printf("%s [%g] : ", question, *valeur);
    if (lire_ligne(ligne, sizeof ligne) != 0) {
        return -1;
    }
    if (ligne[0] == '\0') {
        return 0;
    }
    if (sscanf(ligne, "%f", &lu) != 1) {
        return -1;
    }
    *valeur = lu;
    return 0;
}

static int demander_entier(const char *question, int *valeur)
{
    float nombre = (float)*valeur;

    if (demander_nombre(question, &nombre) != 0) {
        return -1;
    }
    *valeur = (int)nombre;
    return 0;
}

/* ---------- Une mesure ---------- */

/* Decision, suivi des alertes, affichage et journal pour une mesure. */
static void traiter_mesure(int numero, time_t instant, float temperature,
                           const Config *config, SuiviAlertes *suivi)
{
    Decision d;
    ResultatAlerte r;
    const char *etat;

    if (!temperature_valide(temperature)) {
        printf("Mesure %3d : %5.1f C | INVALIDE (ignoree)\n", numero, temperature);
        return;
    }

    d = evaluer_temperature(temperature, config);
    r = alertes_traiter(suivi, &d);

    etat = (d.niveau == NORMAL) ? "-" : (r.confirmee ? "CONFIRMEE" : "en attente");
    printf("Mesure %3d : %5.1f C | %-15s | cpt=%d | %-10s | %s\n", numero, temperature,
           niveau_texte(d.niveau), r.compteur, etat, action_texte(r.action));
    if (d.niveau != NORMAL) {
        printf("   -> %s : temperature %s (%.1f C d'ecart)\n", niveau_texte(d.niveau),
               d.direction == DIRECTION_HAUTE ? "trop haute" : "trop basse", d.ecart);
    }

    if (journal_ecrire(instant, temperature, &r) != 0) {
        printf("Erreur : ecriture du journal impossible.\n");
    }
}

/* ---------- Les 3 actions du menu ---------- */

/* Le temps est simule : chaque mesure est datee de "intervalle" secondes apres la
   precedente, sans attendre. "horloge" et "suivi" gardent leur valeur d'une
   surveillance a l'autre. */
static void menu_surveillance(const Config *config, SuiviAlertes *suivi, time_t *horloge)
{
    Simulateur sim;
    time_t maintenant = time(NULL);
    float fixe = (config->seuil_min + config->seuil_max) / 2.0f;
    int mode = 1;
    int nombre = 10;
    int i;

    printf("\nMode du capteur : 1 = aleatoire, 2 = fixe\n");
    if (demander_entier("Mode", &mode) != 0 || (mode != 1 && mode != 2)) {
        printf("Saisie invalide.\n");
        return;
    }
    if (mode == 2 && demander_nombre("Temperature fixe (C)", &fixe) != 0) {
        printf("Saisie invalide.\n");
        return;
    }
    if (demander_entier("Nombre de mesures", &nombre) != 0 || nombre < 1 || nombre > 1000) {
        printf("Saisie invalide.\n");
        return;
    }

    sim_init(&sim, config, 0);
    sim_definir_mode(&sim, mode == 2 ? SIM_FIXE : SIM_ALEATOIRE);
    sim_definir_fixe(&sim, fixe);
    if (*horloge < maintenant) {
        *horloge = maintenant;
    }

    printf("\n");
    for (i = 1; i <= nombre; i++) {
        traiter_mesure(i, *horloge, simuler_temperature(&sim), config, suivi);
        *horloge += config->intervalle_mesure;
    }
}

static void menu_config(Config *config)
{
    Config nouvelle = *config;

    printf("\n(Entree seule = garder la valeur entre crochets)\n");
    if (demander_nombre("Seuil minimum (C)", &nouvelle.seuil_min) != 0 ||
        demander_nombre("Seuil maximum (C)", &nouvelle.seuil_max) != 0 ||
        demander_entier("Intervalle entre mesures (s)", &nouvelle.intervalle_mesure) != 0) {
        printf("Saisie invalide : configuration inchangee.\n");
        return;
    }
    if (sauvegarder_config(&nouvelle) != CONFIG_OK) {
        printf("Valeurs refusees (min < max, intervalle de %d a %d s) : "
               "configuration inchangee.\n", INTERVALLE_MIN, INTERVALLE_MAX);
        return;
    }
    *config = nouvelle;
    printf("Configuration sauvegardee.\n");
}

static void menu_rapport(const Config *config)
{
    Statistiques stats;
    time_t maintenant = time(NULL);
    struct tm *local = localtime(&maintenant);
    int jour;

    if (local == NULL) {
        return;
    }
    jour = (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday;

    if (stats_calculer(jour, config->intervalle_mesure, &stats) != STATS_OK) {
        printf("Aucune mesure aujourd'hui : lance d'abord une surveillance.\n");
        return;
    }

    printf("\n");
    rapport_ecrire(&stats, stdout);
    if (rapport_sauvegarder(&stats) != 0) {
        printf("Erreur : ecriture du rapport impossible.\n");
        return;
    }
    printf("\nRapport enregistre dans %s\n", RAPPORT_FICHIER);
}

/* ---------- Programme principal ---------- */

int main(void)
{
    Config config;
    SuiviAlertes suivi;
    time_t horloge = time(NULL);
    char ligne[64];

    charger_config(&config);
    alertes_init(&suivi);

    for (;;) {
        int choix = 0;

        printf("\n=== ThermoControl IoT ===\n");
        printf("Configuration : min=%.1f max=%.1f intervalle=%d s\n",
               config.seuil_min, config.seuil_max, config.intervalle_mesure);
        printf("1. Lancer la surveillance (simulation)\n");
        printf("2. Modifier la configuration\n");
        printf("3. Generer le rapport journalier\n");
        printf("4. Quitter\n");
        printf("Choix : ");
        if (lire_ligne(ligne, sizeof ligne) != 0 || sscanf(ligne, "%d", &choix) != 1) {
            choix = 0;
        }

        if (choix == 4) {
            break;
        } else if (choix == 1) {
            menu_surveillance(&config, &suivi, &horloge);
        } else if (choix == 2) {
            menu_config(&config);
        } else if (choix == 3) {
            menu_rapport(&config);
        } else {
            printf("Choix invalide.\n");
        }
    }

    printf("Au revoir.\n");
    return 0;
}