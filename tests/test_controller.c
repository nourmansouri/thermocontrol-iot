#include <math.h>
#include <stdio.h>
#include <string.h>

#include "alerts.h"
#include "config.h"
#include "decision.h"

typedef struct {
    int total;
    int echecs;
} Bilan;

static Config config_test(void)
{
    Config c;

    c.seuil_min = 18.0f;
    c.seuil_max = 30.0f;
    c.intervalle_mesure = 5;
    return c;
}

static void verifier_decision(Bilan *b, float t, NiveauAlerte niveau,
                              Direction direction, Action action)
{
    Config c = config_test();
    Decision d = evaluer_temperature(t, &c);

    b->total++;
    if (d.niveau != niveau || d.direction != direction || d.action != action) {
        b->echecs++;
        printf("ECHEC : %.1f C -> %s / %s / %s (attendu : %s / %s / %s)\n", t,
               niveau_texte(d.niveau), direction_texte(d.direction), action_texte(d.action),
               niveau_texte(niveau), direction_texte(direction), action_texte(action));
    }
}

static void verifier_vrai(Bilan *b, int condition, const char *description)
{
    b->total++;
    if (!condition) {
        b->echecs++;
        printf("ECHEC : %s\n", description);
    }
}

/* Envoie une mesure au suivi d'alertes et verifie compteur, confirmation, action. */
static void verifier_etape(Bilan *b, SuiviAlertes *suivi, float t, int compteur,
                           int confirmee, Action action)
{
    Config c = config_test();
    Decision d = evaluer_temperature(t, &c);
    ResultatAlerte r = alertes_traiter(suivi, &d);

    b->total++;
    if (r.compteur != compteur || r.confirmee != confirmee || r.action != action) {
        b->echecs++;
        printf("ECHEC : %.1f C -> compteur=%d confirmee=%d action=%s (attendu : %d %d %s)\n",
               t, r.compteur, r.confirmee, action_texte(r.action),
               compteur, confirmee, action_texte(action));
    }
}

static void tests_decision(Bilan *b)
{
    /* Normal, bornes comprises */
    verifier_decision(b, 24.0f, NORMAL, DIRECTION_AUCUNE, AUCUNE_ACTION);
    verifier_decision(b, 18.0f, NORMAL, DIRECTION_AUCUNE, AUCUNE_ACTION);
    verifier_decision(b, 30.0f, NORMAL, DIRECTION_AUCUNE, AUCUNE_ACTION);

    /* Trop haut : 0.5 / 2.5 / 3.0 / 4.5 / 5.0 / 10 C au-dessus de 30 */
    verifier_decision(b, 30.5f, AVERTISSEMENT, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(b, 32.5f, AVERTISSEMENT, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(b, 33.0f, ALERTE_MODEREE, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(b, 34.5f, ALERTE_MODEREE, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(b, 35.0f, ALERTE_CRITIQUE, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(b, 40.0f, ALERTE_CRITIQUE, DIRECTION_HAUTE, REFROIDIR);

    /* Trop bas : 0.5 / 3.0 / 5.0 / 13 C sous 18 */
    verifier_decision(b, 17.5f, AVERTISSEMENT, DIRECTION_BASSE, CHAUFFER);
    verifier_decision(b, 15.0f, ALERTE_MODEREE, DIRECTION_BASSE, CHAUFFER);
    verifier_decision(b, 13.0f, ALERTE_CRITIQUE, DIRECTION_BASSE, CHAUFFER);
    verifier_decision(b, 5.0f, ALERTE_CRITIQUE, DIRECTION_BASSE, CHAUFFER);

    /* Validite des mesures et textes */
    verifier_vrai(b, temperature_valide(25.0f), "25 C doit etre valide");
    verifier_vrai(b, !temperature_valide(-60.0f), "-60 C doit etre refuse");
    verifier_vrai(b, !temperature_valide(200.0f), "200 C doit etre refuse");
    verifier_vrai(b, !temperature_valide((float)NAN), "NaN doit etre refuse");
    verifier_vrai(b, strcmp(niveau_texte(ALERTE_MODEREE), "ALERTE_MODEREE") == 0,
                  "texte de ALERTE_MODEREE");
}

/* 3 mesures anormales consecutives : confirmation a la troisieme */
static void scenario_confirmation(Bilan *b)
{
    SuiviAlertes s;

    alertes_init(&s);
    verifier_etape(b, &s, 31.0f, 1, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 31.0f, 2, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 31.0f, 3, 1, REFROIDIR);
}

/* Fausse alarme : un retour a la normale remet le compteur a zero */
static void scenario_fausse_alarme(Bilan *b)
{
    SuiviAlertes s;

    alertes_init(&s);
    verifier_etape(b, &s, 31.0f, 1, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 31.0f, 2, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 25.0f, 0, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 31.0f, 1, 0, AUCUNE_ACTION);
}

/* Alerte critique : confirmee tout de suite */
static void scenario_critique(Bilan *b)
{
    SuiviAlertes s;

    alertes_init(&s);
    verifier_etape(b, &s, 36.0f, 1, 1, REFROIDIR);
}

/* Critique puis valeurs moderees : l'alerte reste confirmee jusqu'au retour a la normale */
static void scenario_critique_puis_baisse(Bilan *b)
{
    SuiviAlertes s;

    alertes_init(&s);
    verifier_etape(b, &s, 36.0f, 1, 1, REFROIDIR);
    verifier_etape(b, &s, 33.0f, 2, 1, REFROIDIR);
    verifier_etape(b, &s, 31.0f, 3, 1, REFROIDIR);
    verifier_etape(b, &s, 25.0f, 0, 0, AUCUNE_ACTION);
}

/* Changement de direction : nouvelle serie, il faut 3 mesures basses */
static void scenario_changement_direction(Bilan *b)
{
    SuiviAlertes s;

    alertes_init(&s);
    verifier_etape(b, &s, 31.0f, 1, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 31.0f, 2, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 16.0f, 1, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 16.0f, 2, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 16.0f, 3, 1, CHAUFFER);
}

/* Niveaux differents mais meme direction : ils comptent dans la meme serie */
static void scenario_niveaux_melanges(Bilan *b)
{
    SuiviAlertes s;

    alertes_init(&s);
    verifier_etape(b, &s, 31.0f, 1, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 33.0f, 2, 0, AUCUNE_ACTION);
    verifier_etape(b, &s, 34.0f, 3, 1, REFROIDIR);
}

int main(void)
{
    Bilan b = {0, 0};

    tests_decision(&b);
    scenario_confirmation(&b);
    scenario_fausse_alarme(&b);
    scenario_critique(&b);
    scenario_critique_puis_baisse(&b);
    scenario_changement_direction(&b);
    scenario_niveaux_melanges(&b);

    printf("%d/%d tests reussis\n", b.total - b.echecs, b.total);
    return b.echecs == 0 ? 0 : 1;
}