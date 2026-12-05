
#include "communication.h"
#include "controle.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

static HANDLE serie = INVALID_HANDLE_VALUE;

/* Envoyer un caractere */
static int envoyer(char commande)
{
    DWORD octets;

    if (serie == INVALID_HANDLE_VALUE)
        return 0;

    return WriteFile(serie, &commande, 1, &octets, NULL)
           && octets == 1;
}

/* Lire une ligne envoyee par l'ESP32 */
static int recevoir(char *ligne, int taille)
{
    DWORD debut = GetTickCount();
    DWORD octets;
    char caractere;
    int i = 0;

    while (GetTickCount() - debut < 3000) {

        if (!ReadFile(serie, &caractere, 1, &octets, NULL))
            return 0;

        if (octets == 0)
            continue;

        if (caractere == '\r')
            continue;

        if (caractere == '\n') {

            if (i == 0)
                continue;

            ligne[i] = '\0';
            return 1;
        }

        if (i >= taille - 1)
            return 0;

        ligne[i++] = caractere;
    }

    return 0;
}

/* Envoyer une commande et verifier la reponse */
int envoyer_commande(char commande)
{
    char reponse[64];
    char attendue[16];

    snprintf(attendue, sizeof attendue,
             "OK %c", commande);

    if (!envoyer(commande))
        return 0;

    if (!recevoir(reponse, sizeof reponse))
        return 0;

    return strcmp(reponse, attendue) == 0;
}

/* Ouvrir et configurer le port serie */
int connecter_esp32(const char *port)
{
    char chemin[32];

    snprintf(chemin, sizeof chemin, "\\\\.\\%s", port);

    serie = CreateFileA(
        chemin,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (serie == INVALID_HANDLE_VALUE) {

        printf("Impossible d'ouvrir %s.\n", port);
        printf("Erreur Windows : %lu\n",
               (unsigned long)GetLastError());

        return 0;
    }

    DCB config = {0};
    config.DCBlength = sizeof(DCB);

    if (!GetCommState(serie, &config))
        goto erreur;

    config.BaudRate = CBR_115200;
    config.ByteSize = 8;
    config.StopBits = ONESTOPBIT;
    config.Parity = NOPARITY;
    config.fBinary = TRUE;
    config.fParity = FALSE;

    config.fOutxCtsFlow = FALSE;
    config.fOutxDsrFlow = FALSE;
    config.fDsrSensitivity = FALSE;
    config.fOutX = FALSE;
    config.fInX = FALSE;
    config.fAbortOnError = FALSE;
    config.fDtrControl = DTR_CONTROL_DISABLE;
    config.fRtsControl = RTS_CONTROL_DISABLE;

    if (!SetCommState(serie, &config))
        goto erreur;

    COMMTIMEOUTS delais = {0};

    delais.ReadIntervalTimeout = MAXDWORD;
    delais.ReadTotalTimeoutConstant = 100;
    delais.WriteTotalTimeoutConstant = 1000;

    if (!SetCommTimeouts(serie, &delais))
        goto erreur;

    /* Attendre le demarrage de la carte */
    Sleep(2500);

    PurgeComm(serie, PURGE_RXCLEAR | PURGE_TXCLEAR);

    /* Verifier que l'ESP32 repond */
    if (!envoyer_commande('P'))
        goto erreur;

    printf("ESP32 connecte sur %s.\n", port);

    return 1;

erreur:

    printf("Erreur de communication avec l'ESP32.\n");

    CloseHandle(serie);
    serie = INVALID_HANDLE_VALUE;

    return 0;
}

/* Demander une mesure au DHT11 */
int lire_temperature_reelle(float *temperature)
{
    char reponse[64];
    double valeur;

    if (!envoyer('M'))
        return 0;

    if (!recevoir(reponse, sizeof reponse))
        return 0;

    if (strncmp(reponse, "T:", 2) != 0)
        return 0;

    if (!convertir_nombre(reponse + 2, &valeur))
        return 0;

    if (valeur < 0 || valeur > 50)
        return 0;

    *temperature = (float)valeur;

    return 1;
}

/* Eteindre les alertes et fermer le port */
void deconnecter_esp32(void)
{
    if (serie != INVALID_HANDLE_VALUE) {

        envoyer_commande('X');

        CloseHandle(serie);
        serie = INVALID_HANDLE_VALUE;
    }
}
