
# ThermoControl IoT

## Presentation

Systeme intelligent de surveillance thermique
d'une salle informatique, realise en langage C
avec une carte ESP32.

## Objectifs

- Surveiller la temperature.
- Detecter les temperatures anormales.
- Eviter les fausses alarmes.
- Commander des dispositifs d'alerte.
- Enregistrer et analyser les mesures.

## Fonctionnalites

1. Gestion de la configuration.
2. Simulation aleatoire ou fixe.
3. Moteur de decision.
4. Journalisation avec timestamp.
5. Gestion de trois niveaux d'alerte.
6. Statistiques et rapport journalier.
7. Acquisition reelle avec le DHT11.
8. Commande des LEDs et du buzzer.
9. Tableau de bord HTML.

## Materiel

- ESP32 WROOM-32.
- DHT11 : GPIO 4.
- LED verte : GPIO 25.
- LED rouge : GPIO 26.
- Buzzer actif facultatif : commande GPIO 33.
- Deux resistances pour les LEDs.

## Architecture

Le programme principal est developpe en C.

L'ESP32 est programme avec Arduino IDE.

Les deux programmes communiquent par USB
a une vitesse de 115200 baud.

Le moteur de decision est execute sur l'ordinateur.

## Niveaux d'alerte

| Niveau | Signal |
|--------|--------|
| Normal | LED verte |
| Avertissement | LED rouge clignotement lent |
| Alerte moderee | LED rouge clignotement rapide |
| Alerte critique | LED rouge fixe et buzzer |

Les alertes non critiques sont confirmees
apres trois mesures anormales consecutives
dans la meme direction.

Une alerte critique est immediate.

## Configuration par defaut

- Seuil minimum : 18 degres.
- Seuil maximum : 30 degres.
- Intervalle : 5 secondes.
- Port serie : COM7.

## Installation

Installer GCC, Make et Arduino IDE.

Installer les bibliotheques Adafruit DHT
et Adafruit Unified Sensor.

Televerser thermocontrol.ino vers l'ESP32.

Fermer le moniteur serie avant de lancer
l'application C.

## Compilation

Depuis le dossier controller :

    make

## Execution

    .\thermocontrol.exe

## Tests

    make test
    .\test_controller.exe

## Interface graphique

Ouvrir le fichier :

    controller/data/dashboard.html

La page est generee automatiquement.

## Modes de fonctionnement

- Simulation sans materiel.
- Simulation avec alertes physiques.
- Surveillance reelle avec le DHT11.

Les statistiques reelles et simulees sont separees.

## Fichiers generes

- journal.txt
- rapport_journalier.txt
- dashboard.html

## Limites

La duree des alertes est estimee a partir
de l'intervalle associe a chaque mesure.

Les actions de chauffage et de refroidissement
sont virtuelles.

Le systeme est un prototype pedagogique.
Le buzzer necessite une commande electrique
compatible avec ses caracteristiques.

## Validation

Les tests de validation ont permis de verifier :

- La gestion et la sauvegarde de la configuration.
- La simulation aleatoire et fixe.
- Les differents niveaux d'alerte.
- La confirmation apres trois mesures consecutives.
- La detection immediate des alertes critiques.
- La communication serie avec l'ESP32.
- L'acquisition de la temperature avec le DHT11.
- Le fonctionnement des LEDs et du buzzer.
- La journalisation et les statistiques.
- La generation du tableau de bord HTML.

Tous les tests effectues sont reussis.