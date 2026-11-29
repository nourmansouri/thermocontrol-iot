#include "alerts.h"

#include <stddef.h>
#include <string.h>

void alertes_init(SuiviAlertes *suivi)
{
    if (suivi == NULL) {
        return;
    }
    suivi->direction = DIRECTION_AUCUNE;
    suivi->compteur = 0;
    suivi->confirmee = 0;
}

ResultatAlerte alertes_traiter(SuiviAlertes *suivi, const Decision *decision)
{
    ResultatAlerte r;

    memset(&r, 0, sizeof r); /* resultat neutre : NORMAL, compteur 0, AUCUNE_ACTION */
    if (suivi == NULL || decision == NULL) {
        return r;
    }
    r.decision = *decision;

    if (decision->niveau == NORMAL) {
        alertes_init(suivi); /* retour a la normale : tout est remis a zero */
    } else {
        if (decision->direction == suivi->direction) {
            suivi->compteur++;
        } else { /* premiere mesure anormale, ou changement de direction */
            suivi->direction = decision->direction;
            suivi->compteur = 1;
            suivi->confirmee = 0;
        }
        if (decision->niveau == ALERTE_CRITIQUE || suivi->compteur >= ALERTES_CONFIRMATION) {
            suivi->confirmee = 1;
        }
    }

    r.compteur = suivi->compteur;
    r.confirmee = suivi->confirmee;
    r.action = r.confirmee ? decision->action : AUCUNE_ACTION;
    return r;
}