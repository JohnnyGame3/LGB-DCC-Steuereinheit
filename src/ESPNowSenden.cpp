#include "defines.h"
#include "ESPNowSenden.h"

esp_now_peer_info_t peerInfo;
bool espNowConnected = false;

// Ziel-MAC: Standardwert, wird beim Start ggf. aus NVS überschrieben (SetupNVS)
uint8_t receiverAddress[6] = {0x48, 0xCA, 0x43, 0x9A, 0x51, 0x90};


void SetupESP_NOW()
{
  // Setze den ESP32 als Wi-Fi Station
  WiFi.mode(WIFI_STA);


  // Initialisiere ESP-NOW
  if (esp_now_init() != ESP_OK) 
  {
    //Serial.println("Fehler beim Initialisieren von ESP-NOW");
    espNowConnected = false;
    return;
  }  

  // Registriere den Callback für das Senden von Daten
  esp_now_register_send_cb(OnDataSent);   
  
  // Füge den Peer (Empfänger) hinzu
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 1;  // Kanal 1 verwenden
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) 
  {
    //Serial.println("Fehler beim Hinzufügen des Empfängers");
    espNowConnected = false;
    return;
  }
  espNowConnected = true;  // Setze auf true nach erfolgreichem Setup
}

// Ziel-MAC zur Laufzeit wechseln: alten Peer entfernen, neuen hinzufügen
void ZielMacUebernehmen()
{
  if (!espNowConnected) return;

  esp_now_del_peer(peerInfo.peer_addr);               // alten Peer löschen
  memcpy(peerInfo.peer_addr, receiverAddress, 6);     // neue Adresse eintragen
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);
}

// Callback für das Senden von Daten
void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) 
{
  // bleibt leer (oder später: Status auswerten)
}

char jsonData[100];

// Funktion, um Daten von einer LOK zu serialisieren und zu senden
void SerialisierenUndSenden(LOK &lok) 
{
  JsonDocument doc;
  lok.toJson(doc); // LOK-Objekt in JSON umwandeln

  serializeJson(doc, jsonData, sizeof(jsonData)); // JSON-Dokument in char[] schreiben
  esp_now_send(receiverAddress, (uint8_t *)jsonData, sizeof(jsonData)); // Daten senden
}

// Funktion, um Daten von einer WEICHE zu serialisieren und zu senden
void SerialisierenUndSenden(WEICHE &weiche) 
{
  JsonDocument doc;
  weiche.toJson(doc); // WEICHE-Objekt in JSON umwandeln

  serializeJson(doc, jsonData, sizeof(jsonData)); // JSON-Dokument in char[] schreiben
  esp_now_send(receiverAddress, (uint8_t *)jsonData, sizeof(jsonData)); // Daten senden
}