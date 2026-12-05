
#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#define PORT_ESP32 "COM7"

int connecter_esp32(const char *port);

int envoyer_commande(char commande);

int lire_temperature_reelle(float *temperature);

void deconnecter_esp32(void);

#endif
