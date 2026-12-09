#include <Arduino.h>
#include "defines.h"
#include "ESPNowSenden.h"
#include "InputVerarbeitung.h"
#include "Anzeige.h"
#include <esp_system.h>


// Funktion für die erste Loop (Core 0)
void LoopCore0DCC(void *parameter)
{
  while (true)
  {
    EingabeErkennen();
    vTaskDelay(5 / portTICK_PERIOD_MS);  // 5ms Pause
  }
}
 
// Funktion für die zweite Loop (Core 1)
void LoopCore1ESPNow(void *parameter)
{
  //vTaskDelay(2000 / portTICK_PERIOD_MS);  // 1 Sekunde warten
  while(true)
  {
    DisplayAnzeignAuswahl();
    vTaskDelay(25 / portTICK_PERIOD_MS);  // 10ms Pause
  }
}

 
// Hilfsmethode zum Erstellen einer Task
void CreateTask(void (*taskFunction)(void *), const char *taskName, uint32_t stackSize, uint8_t priority, uint8_t core)
{
  xTaskCreatePinnedToCore
  (
    taskFunction,   // Zeiger auf die Task-Funktion
    taskName,       // Name der Task
    stackSize,      // Stackgröße in Bytes
    NULL,           // Parameter für die Task (optional)
    priority,       // Priorität der Task
    NULL,           // Task-Handle (nicht verwendet)
    core            // Core, auf dem die Task laufen soll
  );
}

void setup() 
{
  Serial.begin(115200);
  delay(300);
  Serial.printf("Reset-Grund: %d\n", (int)esp_reset_reason());

  for(int i = 4; i <= 8; i++)  pinMode(i, INPUT_PULLUP);
  for(int i = 14; i <= 17; i++) pinMode(i, INPUT_PULLUP);
  pinMode(TASTER_LOK2_AKTIV, INPUT_PULLUP);
  pinMode(POTI, INPUT_PULLUP);

  // Beide SPI-Geräte erst mal "abwählen"
  pinMode(TFT_CS, OUTPUT); digitalWrite(TFT_CS, HIGH);
  pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);

  SPI.begin(TFT_SCK, SD_MISO, TFT_MOSI, -1);   // Pins explizit, für alle SPI-Geräte
  delay(300);                                  // Versorgung stabilisieren lassen

  bool sdOk = SetupSD();
  Serial.printf("SD: %s\n", sdOk ? "ok" : "FEHLER");
  if (sdOk) { SDLokEinlesen(); SDWeicheEinlesen(); }
  StandardWerteSetzen();                       // füllt nur, was fehlt
  Serial.printf("Loks: %d, Weichen: %d\n", lokZeilenAnzahl, weichenAnzahl);
  DisableSD();

  SetupDisplay();
  Serial.println("Display ok");

  SetupEncoder();
  SetupESP_NOW();                              // jetzt VOR den Tasks
  Serial.println("ESP-NOW ok");

  CreateTask(LoopCore0DCC, "TaskCore0", 10000, 2, 0);   // Eingabe: Priorität 2
  CreateTask(LoopCore1ESPNow, "TaskCore1", 10000, 1, 1); // Display: Priorität 1
  Serial.println("Setup fertig");
}

/*
void setup() 
{
  for(int i = 4; i <= 8; i++)
  {
    pinMode(i,INPUT_PULLUP);
  }
  for(int i = 14; i <= 17; i++)
  {
    pinMode(i,INPUT_PULLUP);
  }
  pinMode(TASTER_LOK2_AKTIV,INPUT_PULLUP);
  pinMode(POTI, INPUT_PULLUP);

  SPI.begin();  // Einmal hier, für alle SPI-Geräte

  SetupSD();  // SPI für den Kartenleser initialisieren
  delay(100); // Warten, bis der SD-Kartenleser bereit ist

  SDLokEinlesen();  // Einlesen der Lok-Datei
  SDWeicheEinlesen(); // Einlesen der Weichen-Datei

  delay(200); // Warten bis die Dateinen eingelesen sind
  DisableSD();  // SPD des Kartenllesers deaktivieren
  delay(100); // Warten bis der Kartenleser deaktiviert ist

  SetupDisplay();  // Display initialisieren

  SetupEncoder();

  // Tasks erstellen
  CreateTask(LoopCore0DCC, "TaskCore0", 10000, 1, 0); // Task auf Core 0
  CreateTask(LoopCore1ESPNow, "TaskCore1", 10000, 1, 1); // Task auf Core 1

  SetupESP_NOW();

}
*/

void loop() 
{
  // Der normale loop()-Code bleibt leer oder wird nur minimal verwendet

}
