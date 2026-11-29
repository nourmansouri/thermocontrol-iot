#include "logger.h"

#include <stdio.h>

int journal_ecrire(time_t instant, float temperature, const ResultatAlerte *resultat)
{
    FILE *fichier;
    char date[32];
    struct tm *local;

    if (resultat == NULL) {
        return -1;
    }

    /* Transforme l'instant en texte "2026-11-29 10:00:05" */
    local = localtime(&instant);
    if (local == NULL || strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", local) == 0) {
        return -1;
    }

    fichier = fopen(JOURNAL_FICHIER, "a"); /* "a" = ajouter a la fin du fichier */
    if (fichier == NULL) {
        return -1;
    }

    fprintf(fichier, "%s | %.1f | %s | %s | %s\n", date, temperature,
            niveau_texte(resultat->decision.niveau),
            resultat->confirmee ? "OUI" : "NON",
            action_texte(resultat->action));

    return fclose(fichier) == 0 ? 0 : -1;
}