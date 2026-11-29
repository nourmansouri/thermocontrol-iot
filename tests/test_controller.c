#include <math.h>
#include <stdio.h>
#include <string.h>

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

int main(void)
{
    Bilan b = {0, 0};

    /* Normal, bornes comprises */
    verifier_decision(&b, 24.0f, NORMAL, DIRECTION_AUCUNE, AUCUNE_ACTION);
    verifier_decision(&b, 18.0f, NORMAL, DIRECTION_AUCUNE, AUCUNE_ACTION);
    verifier_decision(&b, 30.0f, NORMAL, DIRECTION_AUCUNE, AUCUNE_ACTION);

    /* Trop haut : 0.5 / 2.5 / 3.0 / 4.5 / 5.0 / 10 C au-dessus de 30 */
    verifier_decision(&b, 30.5f, AVERTISSEMENT, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(&b, 32.5f, AVERTISSEMENT, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(&b, 33.0f, ALERTE_MODEREE, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(&b, 34.5f, ALERTE_MODEREE, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(&b, 35.0f, ALERTE_CRITIQUE, DIRECTION_HAUTE, REFROIDIR);
    verifier_decision(&b, 40.0f, ALERTE_CRITIQUE, DIRECTION_HAUTE, REFROIDIR);

    /* Trop bas : 0.5 / 3.0 / 5.0 / 13 C sous 18 */
    verifier_decision(&b, 17.5f, AVERTISSEMENT, DIRECTION_BASSE, CHAUFFER);
    verifier_decision(&b, 15.0f, ALERTE_MODEREE, DIRECTION_BASSE, CHAUFFER);
    verifier_decision(&b, 13.0f, ALERTE_CRITIQUE, DIRECTION_BASSE, CHAUFFER);
    verifier_decision(&b, 5.0f, ALERTE_CRITIQUE, DIRECTION_BASSE, CHAUFFER);

    /* Validite des mesures et textes */
    verifier_vrai(&b, temperature_valide(25.0f), "25 C doit etre valide");
    verifier_vrai(&b, !temperature_valide(-60.0f), "-60 C doit etre refuse");
    verifier_vrai(&b, !temperature_valide(200.0f), "200 C doit etre refuse");
    verifier_vrai(&b, !temperature_valide((float)NAN), "NaN doit etre refuse");
    verifier_vrai(&b, strcmp(niveau_texte(ALERTE_MODEREE), "ALERTE_MODEREE") == 0,
                  "texte de ALERTE_MODEREE");

    printf("%d/%d tests reussis\n", b.total - b.echecs, b.total);
    return b.echecs == 0 ? 0 : 1;
}