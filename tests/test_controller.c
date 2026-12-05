
#include <assert.h>
#include <math.h>
#include "historique.h"

int main(void)
{
    Config c = {18, 30, 5};
    Etat e = {0};
    double nombre;

    /* Tests de configuration */
    assert(valider_config(&c));
    assert(!valider_config(&(Config){30, 18, 5}));
    assert(!valider_config(&(Config){18, 30, 0}));
    assert(!valider_config(&(Config){18, 30, 3601}));
    assert(!valider_config(&(Config){18, NAN, 5}));

    /* Tests de conversion */
    assert(convertir_nombre("25.5", &nombre) && nombre == 25.5);
    assert(!convertir_nombre("25abc", &nombre));
    assert(!convertir_nombre("nan", &nombre));
    assert(!convertir_nombre("", &nombre));

    /* Tests des niveaux d'alerte */
    assert(evaluer_temperature(18, &c) == NORMAL);
    assert(evaluer_temperature(30, &c) == NORMAL);
    assert(evaluer_temperature(31, &c) == AVERTISSEMENT);
    assert(evaluer_temperature(33, &c) == ALERTE_MODEREE);
    assert(evaluer_temperature(35, &c) == ALERTE_CRITIQUE);
    assert(evaluer_temperature(17, &c) == AVERTISSEMENT);
    assert(evaluer_temperature(15, &c) == ALERTE_MODEREE);
    assert(evaluer_temperature(13, &c) == ALERTE_CRITIQUE);

    assert(!temperature_valide(NAN));
    assert(!temperature_valide(200));

    /* Fausse alarme */
    traiter_temperature(31, &c, &e);
    assert(e.compteur == 1 && !e.confirmee);

    traiter_temperature(25, &c, &e);
    assert(e.compteur == 0 && !e.confirmee);

    /* Confirmation apres trois mesures */
    traiter_temperature(31, &c, &e);
    traiter_temperature(31, &c, &e);
    assert(e.compteur == 2 && !e.confirmee);

    traiter_temperature(31, &c, &e);
    assert(e.compteur == 3 && e.confirmee && e.nouvel_evenement);

    /* Pas de double comptage */
    traiter_temperature(31, &c, &e);
    assert(e.confirmee && !e.nouvel_evenement);

    traiter_temperature(34, &c, &e);
    assert(e.confirmee && e.nouvel_evenement);

    /* Changement de direction */
    traiter_temperature(17, &c, &e);
    assert(e.direction == BASSE && e.compteur == 1 && !e.confirmee);

    /* Alerte critique immediate */
    traiter_temperature(12, &c, &e);
    assert(e.confirmee && e.niveau == ALERTE_CRITIQUE &&
           e.nouvel_evenement);

    traiter_temperature(17, &c, &e);
    assert(e.confirmee);

    /* Retour a la normale */
    traiter_temperature(25, &c, &e);
    assert(e.niveau == NORMAL && !e.confirmee);

    /* Simulation aleatoire */
    for (int i = 0; i < 100; i++) {
        float t = simuler_temperature();
        assert(t >= 10 && t <= 40);
    }

    printf("Tous les tests reussis.\n");

    return 0;
}
