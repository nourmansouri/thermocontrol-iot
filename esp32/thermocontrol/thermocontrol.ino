
#include <DHT.h>

// Broches des composants
#define CAPTEUR 4
#define LED_VERTE 25
#define LED_ROUGE 26
#define BUZZER 33

DHT dht(CAPTEUR, DHT11);

char niveau = 'X';

unsigned long derniereCommande = 0;

void setup()
{
    Serial.begin(115200);

    dht.begin();

    pinMode(LED_VERTE, OUTPUT);
    pinMode(LED_ROUGE, OUTPUT);
    pinMode(BUZZER, OUTPUT);

    digitalWrite(LED_VERTE, LOW);
    digitalWrite(LED_ROUGE, LOW);
    digitalWrite(BUZZER, LOW);
}

void loop()
{
    if (Serial.available() > 0)
    {
        char commande = Serial.read();

        // Verification de la connexion
        if (commande == 'P')
        {
            Serial.println("OK P");
        }

        // Lecture de la temperature
        else if (commande == 'M')
        {
            float temperature = dht.readTemperature();

            if (isnan(temperature))
            {
                Serial.println("ERREUR");
            }
            else
            {
                Serial.print("T:");
                Serial.println(temperature);
            }
        }

        // Reception du niveau d'alerte
        else if ((commande >= '0' && commande <= '3')
                 || commande == 'X')
        {
            niveau = commande;

            derniereCommande = millis();

            Serial.print("OK ");
            Serial.println(commande);
        }
    }

    // Arret automatique si la communication est perdue
    if (millis() - derniereCommande >= 5000)
    {
        niveau = 'X';
    }

    // LED verte : etat normal
    digitalWrite(LED_VERTE, niveau == '0');

    // Avertissement
    if (niveau == '1')
    {
        digitalWrite(LED_ROUGE, (millis() / 500) % 2);
    }

    // Alerte moderee
    else if (niveau == '2')
    {
        digitalWrite(LED_ROUGE, (millis() / 150) % 2);
    }

    // Alerte critique
    else
    {
        digitalWrite(LED_ROUGE, niveau == '3');
    }

    // Buzzer uniquement en cas d'alerte critique
    digitalWrite(BUZZER, niveau == '3');
}
