#include "historique.h"

/* Nom du mode */
static const char *source_texte(char source)
{
    if (source == REEL)
        return "Mode r&eacute;el";

    return "Mode simulation";
}

/* Recuperation de la date actuelle */
int jour_actuel(void)
{
    time_t maintenant = time(NULL);
    struct tm *date = localtime(&maintenant);

    if (!date)
        return 0;

    return (date->tm_year + 1900) * 10000
           + (date->tm_mon + 1) * 100
           + date->tm_mday;
}

/* Enregistrement d'une mesure */
int journal_ecrire(time_t instant, float t,
                   const Etat *etat, int intervalle,
                   char source)
{
    char date[32];
    struct tm *d = localtime(&instant);

    if (!d || !strftime(date, sizeof date,
                        "%Y-%m-%d %H:%M:%S", d))
        return 0;

    FILE *f = fopen(JOURNAL_FICHIER, "a");

    if (!f)
        return 0;

    int resultat = fprintf(f,
        "%s | %.9g | %d | %d | %d | %d | %c | %s | %s\n",
        date,
        t,
        etat->niveau,
        etat->confirmee,
        etat->nouvel_evenement,
        intervalle,
        source,
        niveau_texte(etat->niveau),
        action_texte(etat));

    return fclose(f) == 0 && resultat >= 0;
}

/* Calcul des statistiques journalieres */
int stats_calculer(int jour, char source,
                   Statistiques *s)
{
    *s = (Statistiques){0};
    s->jour = jour;

    FILE *f = fopen(JOURNAL_FICHIER, "r");

    if (!f)
        return 0;

    char ligne[256], heure[16], origine;

    int annee, mois, jour_mois;
    int niveau, confirmee, evenement, intervalle;

    float t;
    double somme = 0;

    while (fgets(ligne, sizeof ligne, f))
    {
        int lus = sscanf(ligne,
            "%d-%d-%d %15s | %f | %d | %d | %d | %d | %c",
            &annee, &mois, &jour_mois, heure,
            &t, &niveau, &confirmee,
            &evenement, &intervalle, &origine);

        /* Ignorer les lignes incorrectes */
        if (lus != 10)
            continue;

        /* Filtrer par date et par mode */
        if (annee * 10000 + mois * 100 + jour_mois != jour ||
            origine != source)
            continue;

        /* Verification des donnees */
        if (!temperature_valide(t) ||
            niveau < 0 || niveau > 3 ||
            intervalle < INTERVALLE_MIN ||
            intervalle > INTERVALLE_MAX ||
            confirmee < 0 || confirmee > 1 ||
            evenement < 0 || evenement > 1 ||
            (niveau == NORMAL && confirmee) ||
            (evenement && !confirmee))
            continue;

        /* Minimum */
        if (s->mesures == 0 || t < s->temp_min)
            s->temp_min = t;

        /* Maximum */
        if (s->mesures == 0 || t > s->temp_max)
            s->temp_max = t;

        somme += t;
        s->mesures++;

        /* Nombre d'alertes */
        if (evenement)
            s->alertes[niveau]++;

        /* Duree estimee des alertes */
        if (confirmee)
            s->duree_alerte_s += intervalle;
    }

    int erreur = ferror(f);

    fclose(f);

    if (erreur || s->mesures == 0)
        return 0;

    s->temp_moyenne = somme / s->mesures;

    return 1;
}

/* Ecriture du rapport */
void rapport_ecrire(const Statistiques *s,
                    char source, FILE *f)
{
    fprintf(f, "\n=== %s ===\n",
            source == REEL ? "Mode reel" : "Mode simulation");

    fprintf(f, "Date : %08d\n", s->jour);
    fprintf(f, "Mesures : %d\n", s->mesures);

    if (s->mesures == 0)
    {
        fprintf(f, "Aucune mesure.\n");
        return;
    }

    fprintf(f, "Minimum : %.2f C\n", s->temp_min);
    fprintf(f, "Maximum : %.2f C\n", s->temp_max);
    fprintf(f, "Moyenne : %.2f C\n", s->temp_moyenne);

    for (int i = 1; i <= 3; i++)
    {
        fprintf(f, "Alertes niveau %d : %d\n",
                i, s->alertes[i]);
    }

    fprintf(f, "Duree estimee en alerte : %lld s\n",
            s->duree_alerte_s);
}

/* Sauvegarde du rapport journalier */
int rapport_sauvegarder(void)
{
    Statistiques reel, simulation;

    int jour = jour_actuel();

    int ok_reel = stats_calculer(jour, REEL, &reel);
    int ok_sim = stats_calculer(jour, SIMULATION, &simulation);

    if (!ok_reel && reel.mesures > 0)
        return 0;

    if (!ok_sim && simulation.mesures > 0)
        return 0;

    FILE *f = fopen(RAPPORT_FICHIER, "w");

    if (!f)
        return 0;

    fprintf(f, "THERMOCONTROL - RAPPORT JOURNALIER\n");

    rapport_ecrire(&reel, REEL, f);
    rapport_ecrire(&simulation, SIMULATION, f);

    int erreur = ferror(f);

    return fclose(f) == 0 && !erreur;
}

/* Generation du tableau de bord HTML */
int dashboard_ecrire(const Config *c, float t,
                     const Etat *etat,
                     const Statistiques *s,
                     char source, int connecte)
{
    FILE *f = fopen(DASHBOARD_FICHIER, "w");

    if (!f)
        return 0;

    (void)connecte;

    const char *couleurs[] = {
        "#15803d",
        "#a16207",
        "#c2410c",
        "#b91c1c"
    };

    const char *niveaux[] = {
        "Normal",
        "Avertissement",
        "Alerte mod&eacute;r&eacute;e",
        "Alerte critique"
    };

    /* Etat des LEDs et du buzzer */
    int vert = etat->niveau == NORMAL;

    int buzzer = etat->confirmee &&
                 etat->niveau == ALERTE_CRITIQUE;

    const char *rouge = "off";
    const char *texte_rouge = "&Eacute;teinte";

    if (etat->confirmee)
    {
        if (etat->niveau == AVERTISSEMENT)
        {
            rouge = "lent";
            texte_rouge = "Clignotement lent";
        }
        else if (etat->niveau == ALERTE_MODEREE)
        {
            rouge = "rapide";
            texte_rouge = "Clignotement rapide";
        }
        else if (etat->niveau == ALERTE_CRITIQUE)
        {
            rouge = "on";
            texte_rouge = "Allum&eacute;e";
        }
    }

    const char *confirmation =
        "Temp&eacute;rature dans la zone normale";

    if (etat->niveau != NORMAL)
    {
        confirmation = etat->confirmee
            ? "Alerte confirm&eacute;e"
            : "En attente de confirmation";
    }

    /* Structure HTML et style CSS */
    fputs(
        "<!doctype html>"
        "<html lang='fr'>"
        "<head>"
        "<meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<meta http-equiv='refresh' content='2'>"
        "<title>ThermoControl IoT</title>"

        "<style>"

        "*{box-sizing:border-box}"

        "body{margin:0;background:#f0f4f8;color:#172b42;"
        "font:16px system-ui,Arial,sans-serif}"

        "main{max-width:980px;margin:auto;padding:24px}"

        "header{background:linear-gradient(120deg,#10243a,#225d79);"
        "color:white;padding:28px 32px;border-radius:20px;"
        "margin-bottom:20px}"

        "h1{font-size:30px;margin:0 0 5px}"

        "header p{margin:0;color:#dcebf5}"

        "section{background:white;border:1px solid #e1e8ef;"
        "border-radius:18px;padding:24px;margin-bottom:18px;"
        "box-shadow:0 4px 16px #142b4210}"

        "h2{font-size:18px;margin:0 0 18px}"

        ".hero{text-align:center}"

        ".mode{display:inline-block;background:#edf3f8;"
        "color:#46627c;padding:6px 14px;"
        "border-radius:30px;font-size:13px}"

        ".temperature{font-size:clamp(48px,8vw,76px);"
        "font-weight:750;letter-spacing:-2px;margin:12px 0}"

        ".etat{display:inline-block;font-size:19px;"
        "font-weight:bold;padding:8px 18px;"
        "border:1px solid currentColor;border-radius:30px}"

        ".muted{color:#64748b;font-size:14px}"

        ".grid{display:grid;"
        "grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}"

        ".carte{background:#f5f8fb;border:1px solid #e6edf3;"
        "border-radius:12px;padding:18px 10px;text-align:center}"

        ".carte b{display:block;margin-top:8px;font-size:14px}"

        /* Apparence des LEDs */
        ".led{width:30px;height:30px;border-radius:50%;"
        "margin:0 auto 14px;background:#d7dee7;"
        "border:2px solid #b8c4d1}"

        ".verte.on{background:#22c55e;border-color:#16a34a;"
        "box-shadow:0 0 16px #22c55e88}"

        ".rouge.on,.rouge.lent,.rouge.rapide{"
        "background:#ef4444;border-color:#dc2626;"
        "box-shadow:0 0 16px #ef444488}"

        /* Animation des LEDs */
        ".lent{animation:clignoter 1s step-end infinite}"

        ".rapide{animation:clignoter .3s step-end infinite}"

        "@keyframes clignoter{"
        "0%,100%{opacity:1}"
        "50%{opacity:.18;box-shadow:none}}"

        "@media(prefers-reduced-motion:reduce){"
        ".lent,.rapide{animation:none}}"

        /* Apparence du buzzer */
        ".son{font-size:24px;width:36px;height:36px;"
        "line-height:36px;margin:0 auto 8px;"
        "border-radius:50%;background:#e2e8f0;color:#64748b}"

        ".son.on{background:#fee2e2;color:#b91c1c}"

        /* Statistiques */
        ".valeur{display:block;font-weight:750;"
        "font-size:28px;margin-top:8px}"

        ".ligne{display:flex;justify-content:space-between;"
        "gap:10px;border-bottom:1px solid #e8edf2;"
        "padding:10px 0}"

        /* Boutons */
        "footer{display:flex;gap:12px;"
        "justify-content:center;flex-wrap:wrap}"

        "a{background:#173b57;color:white;text-decoration:none;"
        "padding:12px 18px;border-radius:9px;font-weight:600}"

        "@media(max-width:540px){"
        "main{padding:12px}"
        ".grid{grid-template-columns:1fr}"
        "section{padding:16px}"
        "header{padding:20px}}"

        "</style>"
        "</head>"

        "<body><main>"

        "<header>"
        "<h1>ThermoControl IoT</h1>"
        "<p>Surveillance thermique &middot; Salle informatique</p>"
        "</header>",
        f);

    /* Temperature et niveau d'alerte */
    fprintf(f,
        "<section class='hero'>"

        "<span class='mode'>%s</span>"

        "<div class='temperature' style='color:%s'>"
        "%.1f &deg;C</div>"

        "<span class='etat' style='color:%s'>%s</span>"

        "<p>%s</p>"

        "<p class='muted'>"
        "Zone normale : %.1f &ndash; %.1f &deg;C"
        "</p>"

        "</section>",

        source_texte(source),
        couleurs[etat->niveau],
        t,
        couleurs[etat->niveau],
        niveaux[etat->niveau],
        confirmation,
        c->seuil_min,
        c->seuil_max);

    /* Affichage des LEDs et du buzzer */
    fprintf(f,
        "<section>"

        "<h2>Signaux pr&eacute;vus par la derni&egrave;re d&eacute;cision</h2>"

        "<div class='grid'>"

        "<div class='carte'>"
        "<div class='led verte %s'></div>"
        "LED verte<b>%s</b>"
        "</div>"

        "<div class='carte'>"
        "<div class='led rouge %s'></div>"
        "LED rouge<b>%s</b>"
        "</div>"

        "<div class='carte'>"
        "<div class='son %s'>&#9835;</div>"
        "Buzzer<b>%s</b>"
        "</div>"

        "</div>"
        "</section>",

        vert ? "on" : "off",
        vert ? "Allum&eacute;e" : "&Eacute;teinte",
        rouge,
        texte_rouge,
        buzzer ? "on" : "off",
        buzzer ? "Activ&eacute;" : "D&eacute;sactiv&eacute;");

    /* Statistiques journalieres */
    fprintf(f,
        "<section>"

        "<h2>Statistiques journali&egrave;res</h2>"

        "<div class='grid'>"

        "<div class='carte'>"
        "Minimum"
        "<span class='valeur'>%.1f &deg;C</span>"
        "</div>"

        "<div class='carte'>"
        "Moyenne"
        "<span class='valeur'>%.1f &deg;C</span>"
        "</div>"

        "<div class='carte'>"
        "Maximum"
        "<span class='valeur'>%.1f &deg;C</span>"
        "</div>"

        "</div>"

        "<p class='muted'>%d mesures enregistr&eacute;es</p>"

        "</section>",

        s->temp_min,
        s->temp_moyenne,
        s->temp_max,
        s->mesures);

    /* Resume des alertes */
    fprintf(f,
        "<section>"

        "<h2>R&eacute;sum&eacute; des alertes</h2>"

        "<div class='ligne'>"
        "<span>Avertissements</span>"
        "<b style='color:#a16207'>%d</b>"
        "</div>"

        "<div class='ligne'>"
        "<span>Alertes mod&eacute;r&eacute;es</span>"
        "<b style='color:#c2410c'>%d</b>"
        "</div>"

        "<div class='ligne'>"
        "<span>Alertes critiques</span>"
        "<b style='color:#b91c1c'>%d</b>"
        "</div>"

        "<div class='ligne'>"
        "<span>Dur&eacute;e estim&eacute;e en alerte</span>"
        "<b>%lld s</b>"
        "</div>"

        "</section>"

        "<footer>"
        "<a href='journal.txt'>Historique des mesures</a>"
        "<a href='rapport_journalier.txt'>Rapport journalier</a>"
        "</footer>"

        "</main>"
        "</body></html>",

        s->alertes[1],
        s->alertes[2],
        s->alertes[3],
        s->duree_alerte_s);

    int erreur = ferror(f);

    return fclose(f) == 0 && !erreur;
}