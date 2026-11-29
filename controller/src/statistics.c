#include "statistics.h"

#include <string.h>
#include <time.h>

#include "logger.h"

/* Une ligne du journal, une fois lue. */
typedef struct {
    time_t instant;
    int jour; /* AAAAMMJJ */
    float temperature;
    NiveauAlerte niveau;
    int confirmee;
} LigneJournal;

/* Retrouve le niveau a partir de son texte ("ALERTE_MODEREE"...). */
static int niveau_depuis_texte(const char *texte, NiveauAlerte *niveau)
{
    int i;

    for (i = NORMAL; i <= ALERTE_CRITIQUE; i++) {
        if (strcmp(texte, niveau_texte((NiveauAlerte)i)) == 0) {
            *niveau = (NiveauAlerte)i;
            return 0;
        }
    }
    return -1;
}

/* Lit une ligne "2026-11-29 10:00:05 | 31.5 | AVERTISSEMENT | NON | AUCUNE_ACTION".
   Retourne 0, ou -1 si la ligne est incorrecte. */
static int lire_ligne(const char *ligne, LigneJournal *l)
{
    struct tm t;
    int annee, mois, jour, heure, minute, seconde;
    float temperature;
    char niveau[32], confirmee[8], action[32];

    if (sscanf(ligne, "%d-%d-%d %d:%d:%d | %f | %31s | %7s | %31s", &annee, &mois,
               &jour, &heure, &minute, &seconde, &temperature, niveau, confirmee,
               action) != 10) {
        return -1;
    }
    if (niveau_depuis_texte(niveau, &l->niveau) != 0) {
        return -1;
    }

    memset(&t, 0, sizeof t);
    t.tm_year = annee - 1900;
    t.tm_mon = mois - 1;
    t.tm_mday = jour;
    t.tm_hour = heure;
    t.tm_min = minute;
    t.tm_sec = seconde;
    t.tm_isdst = -1;
    l->instant = mktime(&t); /* date en texte -> nombre de secondes */
    if (l->instant == (time_t)-1) {
        return -1;
    }

    l->jour = annee * 10000 + mois * 100 + jour;
    l->temperature = temperature;
    l->confirmee = (strcmp(confirmee, "OUI") == 0);
    return 0;
}

int stats_calculer(int jour, int intervalle, Statistiques *stats)
{
    FILE *fichier;
    char ligne[256];
    LigneJournal courante;
    LigneJournal precedente = {0};
    int a_precedente = 0;
    double somme = 0.0;

    if (stats == NULL) {
        return STATS_ERR_FICHIER;
    }
    memset(stats, 0, sizeof *stats);
    stats->jour = jour;

    fichier = fopen(JOURNAL_FICHIER, "r");
    if (fichier == NULL) {
        return STATS_ERR_FICHIER;
    }

    while (fgets(ligne, sizeof ligne, fichier) != NULL) {
        double ecart = 0.0;
        int proche = 0; /* 1 si la mesure precedente est toute proche dans le temps */

        /* On ignore les lignes illisibles et celles des autres jours. */
        if (lire_ligne(ligne, &courante) != 0 || courante.jour != jour) {
            continue;
        }

        if (a_precedente) {
            ecart = difftime(courante.instant, precedente.instant);
            proche = (ecart > 0.0 && ecart <= 2.0 * intervalle);
            if (precedente.confirmee) {
                /* la precedente etait en alerte jusqu'a cette mesure */
                stats->duree_alerte_s += proche ? (int)ecart : intervalle;
            }
        }

        /* Nouvel evenement d'alerte : mesure confirmee qui ne prolonge pas
           l'alerte precedente (meme niveau, juste avant). */
        if (courante.confirmee &&
            !(a_precedente && proche && precedente.confirmee &&
              precedente.niveau == courante.niveau)) {
            stats->alertes[courante.niveau]++;
        }

        if (stats->mesures == 0 || courante.temperature < stats->temp_min) {
            stats->temp_min = courante.temperature;
        }
        if (stats->mesures == 0 || courante.temperature > stats->temp_max) {
            stats->temp_max = courante.temperature;
        }
        somme += courante.temperature;
        stats->mesures++;

        precedente = courante;
        a_precedente = 1;
    }
    fclose(fichier);

    if (stats->mesures == 0) {
        return STATS_AUCUNE_MESURE;
    }
    if (precedente.confirmee) { /* derniere mesure du jour, sans suivante */
        stats->duree_alerte_s += intervalle;
    }
    stats->temp_moyenne = (float)(somme / stats->mesures);
    return STATS_OK;
}

void rapport_ecrire(const Statistiques *stats, FILE *sortie)
{
    int j = stats->jour;

    fprintf(sortie, "RAPPORT JOURNALIER\n");
    fprintf(sortie, "Date : %02d/%02d/%04d\n", j % 100, (j / 100) % 100, j / 10000);
    fprintf(sortie, "Nombre de mesures : %d\n\n", stats->mesures);

    fprintf(sortie, "Temperature minimale : %.1f C\n", stats->temp_min);
    fprintf(sortie, "Temperature maximale : %.1f C\n", stats->temp_max);
    fprintf(sortie, "Temperature moyenne : %.1f C\n\n", stats->temp_moyenne);

    fprintf(sortie, "Alertes niveau 1 : %d\n", stats->alertes[AVERTISSEMENT]);
    fprintf(sortie, "Alertes niveau 2 : %d\n", stats->alertes[ALERTE_MODEREE]);
    fprintf(sortie, "Alertes niveau 3 : %d\n\n", stats->alertes[ALERTE_CRITIQUE]);

    fprintf(sortie, "Duree totale en alerte : %d min %02d s\n",
            stats->duree_alerte_s / 60, stats->duree_alerte_s % 60);
}

int rapport_sauvegarder(const Statistiques *stats)
{
    FILE *fichier = fopen(RAPPORT_FICHIER, "w");

    if (fichier == NULL) {
        return -1;
    }
    rapport_ecrire(stats, fichier);
    return fclose(fichier) == 0 ? 0 : -1;
}