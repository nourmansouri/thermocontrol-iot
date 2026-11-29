#include "config.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- Fonctions internes (static = visibles seulement ici) ---------- */

/* Convertit un texte en float. Refuse le texte vide ou avec des restes. */
static int lire_float(const char *texte, float *resultat)
{
    char *fin;
    double valeur = strtod(texte, &fin);

    if (fin == texte || *fin != '\0') {
        return -1;
    }
    *resultat = (float)valeur;
    return 0;
}

static int lire_entier(const char *texte, int *resultat)
{
    char *fin;
    long valeur = strtol(texte, &fin, 10);

    if (fin == texte || *fin != '\0' || valeur < INT_MIN || valeur > INT_MAX) {
        return -1;
    }
    *resultat = (int)valeur;
    return 0;
}

/* Vrai pour une ligne vide ou un commentaire (commence par #). */
static int ligne_ignoree(const char *ligne)
{
    while (*ligne == ' ' || *ligne == '\t') {
        ligne++;
    }
    return *ligne == '\0' || *ligne == '\n' || *ligne == '\r' || *ligne == '#';
}

static void afficher_erreur(int code)
{
    switch (code) {
    case CONFIG_ERR_FICHIER:
        fprintf(stderr, "[CONFIG] Fichier '%s' introuvable ou illisible. ", CONFIG_FICHIER);
        break;
    case CONFIG_ERR_FORMAT:
        fprintf(stderr, "[CONFIG] Format invalide (ligne incorrecte ou cle manquante). ");
        break;
    case CONFIG_ERR_VALEURS:
        fprintf(stderr, "[CONFIG] Valeurs invalides (hors limites ou min >= max). ");
        break;
    default:
        fprintf(stderr, "[CONFIG] Erreur inconnue. ");
        break;
    }
    fprintf(stderr, "Valeurs par defaut utilisees.\n");
}

/* ---------- Fonctions publiques ---------- */

void config_defaut(Config *config)
{
    config->seuil_min = SEUIL_MIN_DEFAUT;
    config->seuil_max = SEUIL_MAX_DEFAUT;
    config->intervalle_mesure = INTERVALLE_DEFAUT;
}

int valider_config(const Config *config)
{
    if (config == NULL) {
        return CONFIG_ERR_PARAM;
    }
    /* On ecrit les tests sous la forme !(a >= x && a <= y) : ainsi une
       valeur NaN (comparaisons toujours fausses) est aussi refusee. */
    if (!(config->seuil_min >= TEMP_LIMITE_BASSE && config->seuil_min <= TEMP_LIMITE_HAUTE)) {
        return CONFIG_ERR_VALEURS;
    }
    if (!(config->seuil_max >= TEMP_LIMITE_BASSE && config->seuil_max <= TEMP_LIMITE_HAUTE)) {
        return CONFIG_ERR_VALEURS;
    }
    if (!(config->seuil_min < config->seuil_max)) {
        return CONFIG_ERR_VALEURS;
    }
    if (config->intervalle_mesure < INTERVALLE_MIN || config->intervalle_mesure > INTERVALLE_MAX) {
        return CONFIG_ERR_VALEURS;
    }
    return CONFIG_OK;
}

int charger_config(Config *config)
{
    Config lue;
    FILE *fichier;
    char ligne[128];
    char cle[32];
    char valeur[32];
    int trouves = 0; /* bit 1 = seuil_min, 2 = seuil_max, 4 = intervalle */
    int erreur_format = 0;
    int code;

    if (config == NULL) {
        return CONFIG_ERR_PARAM;
    }

    config_defaut(config); /* config est toujours utilisable, meme en cas d'erreur */
    config_defaut(&lue);

    fichier = fopen(CONFIG_FICHIER, "r");
    if (fichier == NULL) {
        afficher_erreur(CONFIG_ERR_FICHIER);
        return CONFIG_ERR_FICHIER;
    }

    while (fgets(ligne, sizeof ligne, fichier) != NULL) {
        if (ligne_ignoree(ligne)) {
            continue;
        }
        /* "cle=valeur" : %31[^= \t\r\n] lit la cle jusqu'au '=' ou un espace */
        if (sscanf(ligne, " %31[^= \t\r\n] = %31s", cle, valeur) != 2) {
            erreur_format = 1;
            break;
        }
        if (strcmp(cle, "seuil_min") == 0) {
            if (lire_float(valeur, &lue.seuil_min) != 0) { erreur_format = 1; break; }
            trouves |= 1;
        } else if (strcmp(cle, "seuil_max") == 0) {
            if (lire_float(valeur, &lue.seuil_max) != 0) { erreur_format = 1; break; }
            trouves |= 2;
        } else if (strcmp(cle, "intervalle_mesure") == 0) {
            if (lire_entier(valeur, &lue.intervalle_mesure) != 0) { erreur_format = 1; break; }
            trouves |= 4;
        } else {
            fprintf(stderr, "[CONFIG] Cle inconnue ignoree : %s\n", cle);
        }
    }
    fclose(fichier);

    if (erreur_format || trouves != 7) {
        code = CONFIG_ERR_FORMAT;
    } else {
        code = valider_config(&lue);
    }

    if (code != CONFIG_OK) {
        afficher_erreur(code);
        return code;
    }

    *config = lue; /* copie de toute la structure */
    return CONFIG_OK;
}

int sauvegarder_config(const Config *config)
{
    FILE *fichier;
    int code = valider_config(config);

    if (code != CONFIG_OK) {
        return code; /* on n'ecrit jamais une configuration invalide */
    }

    fichier = fopen(CONFIG_FICHIER, "w");
    if (fichier == NULL) {
        return CONFIG_ERR_FICHIER;
    }
    fprintf(fichier, "seuil_min=%.1f\n", config->seuil_min);
    fprintf(fichier, "seuil_max=%.1f\n", config->seuil_max);
    fprintf(fichier, "intervalle_mesure=%d\n", config->intervalle_mesure);

    if (fclose(fichier) != 0) {
        return CONFIG_ERR_FICHIER;
    }
    return CONFIG_OK;
}