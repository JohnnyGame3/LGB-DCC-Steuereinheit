#ifndef LISTE_H
#define LISTE_H

#include <Arduino.h>

// Lok- und Weichenliste: kommt von der Zentrale und liegt im NVS der Steuereinheit.
void ListeLaden();        // beim Start: aus dem NVS laden und mit der Zentrale abgleichen (nach SetupESP_NOW)
void ListeTick();         // regelmäßig aus dem Eingabe-Task: fragt nach Änderungen
bool ListeBereit();       // neue Liste da und gerade nichts in Benutzung
void ListeAnwenden();     // nur aus dem Display-Task
void ListeEmpfang(const uint8_t *daten, int len);   // aus dem ESP-NOW-Empfang

int Array1DLaenge(const char *Array[]);

#endif
