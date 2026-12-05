
#include "historique.h"
#include "communication.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>

/* Lecture d'un nombre */
static int lire_nombre(const char *question, double *nombre)
{
    char ligne[80];

    printf("%s : ", question);
    fflush(stdout);

    if (!fgets(ligne, sizeof ligne, stdin))
        return 0;

    if (!strchr(ligne, '\n') && !feof(stdin))
    {
        int c;

        while ((c = getchar()) != '\n' && c != EOF)
        {
        }

        return 0;
    }

    return convertir_nombre(ligne, nombre);
}

/* Lecture d'un entier */
static int lire_entier(const char *question,
                       int min, int max, int *nombre)
{
    double valeur;

    if (!lire_nombre(question, &valeur))
        return 0;

    if (valeur < min || valeur > max ||
        valeur != (int)valeur)
        return 0;

    *nombre = (int)valeur;

    return 1;
}

/* Modification de la configuration */
static void modifier_config(Config *config)
{
    double min, max;
    int intervalle;

    if (!lire_nombre("Seuil minimum", &min) ||
        !lire_nombre("Seuil maximum", &max) ||
        !lire_entier("Intervalle (s)",
                     INTERVALLE_MIN,
                     INTERVALLE_MAX,
                     &intervalle) ||
        min < -40 || min > 125 ||
        max < -40 || max > 125)
    {
        printf("Configuration invalide.\n");
        return;
    }

    Config nouvelle = {
        (float)min, (float)max, intervalle
    };

    if (!valider_config(&nouvelle))
    {
        printf("Configuration invalide.\n");
        return;
    }

    if (!sauvegarder_config(&nouvelle))
    {
        printf("Erreur de sauvegarde.\n");
        return;
    }

    *config = nouvelle;

    printf("Configuration sauvegardee.\n");
}

/* Determiner la commande a envoyer */
static char commande_alerte(const Etat *etat)
{
    if (etat->niveau == NORMAL)
        return '0';

    if (!etat->confirmee)
        return 'X';

    return '0' + etat->niveau;
}

/* Attendre entre deux mesures */
static int attendre(int secondes, char commande)
{
    for (int i = 0; i < secondes; i++)
    {
        Sleep(1000);

        // Maintenir la communication avec l'ESP32
        if (i < secondes - 1)
        {
            if (!envoyer_commande(commande))
                return 0;
        }
    }

    return 1;
}

/* Surveillance reelle ou simulee */
static void surveillance(const Config *config,
                         char source)
{
    Etat etat = {0};

    int mode = 1;
    int nombre;
    int materiel = 1;

    double fixe = 0;

    // Choix du mode de simulation
    if (source == SIMULATION)
    {
        if (!lire_entier("1 = aleatoire, 2 = fixe",
                         1, 2, &mode))
        {
            printf("Mode invalide.\n");
            return;
        }

        if (mode == 2)
        {
            if (!lire_nombre("Temperature fixe", &fixe) ||
                fixe < -50 || fixe > 150)
            {
                printf("Temperature invalide.\n");
                return;
            }
        }

        if (!lire_entier("Utiliser ESP32 ? 1=Oui, 0=Non",
                         0, 1, &materiel))
        {
            printf("Choix invalide.\n");
            return;
        }
    }

    if (!lire_entier("Nombre de mesures",
                     1, 1000, &nombre))
    {
        printf("Nombre invalide.\n");
        return;
    }

    // Connexion si le materiel est necessaire
    if (materiel)
    {
        if (!connecter_esp32(PORT_ESP32))
            return;
    }

    float temperature = 0;
    Statistiques stats = {0};

    int mesure_enregistree = 0;

    for (int i = 0; i < nombre; i++)
    {
        // Acquisition de la temperature
        if (source == REEL)
        {
            if (!lire_temperature_reelle(&temperature))
            {
                printf("Erreur de lecture du capteur.\n");
                break;
            }
        }
        else
        {
            if (mode == 1)
                temperature = simuler_temperature();

            else
                temperature = (float)fixe;
        }

        // Moteur de decision
        traiter_temperature(temperature, config, &etat);

        // Affichage dans le terminal
        printf("Mesure %d : %.2f C | %s | Compteur=%d | %s\n",
               i + 1,
               temperature,
               niveau_texte(etat.niveau),
               etat.compteur,
               confirmation_texte(&etat));

        // Determination de la commande
        char commande = commande_alerte(&etat);

        // Commande physique
        int commande_ok = 1;

        if (materiel)
            commande_ok = envoyer_commande(commande);

        // Enregistrement dans le journal
        if (!journal_ecrire(time(NULL),
                            temperature,
                            &etat,
                            config->intervalle_mesure,
                            source))
        {
            printf("Erreur journal.\n");
            break;
        }

        mesure_enregistree = 0;

        // Calcul des statistiques
        if (!stats_calculer(jour_actuel(), source, &stats))
        {
            printf("Erreur statistiques.\n");
            break;
        }

        mesure_enregistree = 1;

        // Mise a jour du rapport
        if (!rapport_sauvegarder())
            printf("Erreur rapport.\n");

        // Mise a jour de l'interface
        if (!dashboard_ecrire(config,
                              temperature,
                              &etat,
                              &stats,
                              source,
                              materiel && commande_ok))
        {
            printf("Erreur interface.\n");
        }

        if (!commande_ok)
        {
            printf("Communication interrompue.\n");
            break;
        }

        // Attente reelle si l'ESP32 est utilise
        if (materiel)
        {
            if (!attendre(config->intervalle_mesure,
                          commande))
            {
                printf("Connexion perdue.\n");
                break;
            }
        }
    }

    // Arreter les LEDs et le buzzer
    if (materiel)
        deconnecter_esp32();

    // Indiquer que la surveillance est terminee
    if (mesure_enregistree)
    {
        dashboard_ecrire(config,
                         temperature,
                         &etat,
                         &stats,
                         source,
                         0);
    }

    printf("Surveillance terminee.\n");
    printf("Interface : %s\n", DASHBOARD_FICHIER);
}

/* Afficher le rapport journalier */
static void afficher_rapport(void)
{
    Statistiques reel;
    Statistiques simulation;

    int jour = jour_actuel();

    int ok_reel = stats_calculer(jour, REEL, &reel);
    int ok_sim = stats_calculer(jour, SIMULATION, &simulation);

    if (ok_reel)
        rapport_ecrire(&reel, REEL, stdout);
    else
        printf("Aucune mesure reelle exploitable.\n");

    if (ok_sim)
        rapport_ecrire(&simulation, SIMULATION, stdout);
    else
        printf("Aucune mesure simulee exploitable.\n");

    if (ok_reel || ok_sim)
    {
        if (!rapport_sauvegarder())
            printf("Erreur rapport.\n");
    }
}

/* Programme principal */
int main(void)
{
    Config config;

    srand((unsigned)time(NULL));

    if (!charger_config(&config))
        printf("Configuration par defaut.\n");

    while (1)
    {
        printf("\n=== ThermoControl IoT ===\n");

        printf("Min=%.2f | Max=%.2f | Intervalle=%d s\n",
               config.seuil_min,
               config.seuil_max,
               config.intervalle_mesure);

        printf("\n1. Simulation\n");
        printf("2. Surveillance reelle (ESP32)\n");
        printf("3. Modifier la configuration\n");
        printf("4. Rapport journalier\n");
        printf("5. Quitter\n");

        int choix;

        if (!lire_entier("Choix", 1, 5, &choix))
        {
            if (feof(stdin) || ferror(stdin))
                break;

            printf("Choix invalide.\n");
            continue;
        }

        switch (choix)
        {
            case 1:
                surveillance(&config, SIMULATION);
                break;

            case 2:
                surveillance(&config, REEL);
                break;

            case 3:
                modifier_config(&config);
                break;

            case 4:
                afficher_rapport();
                break;

            case 5:
                return 0;
        }
    }

    return 0;
}
