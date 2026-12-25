#include "defines.h"
#include "ESPNowSenden.h"
#include "Liste.h"
#include "Reichweite.h"

static void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *daten, int len)
{
  ListeEmpfang(daten, len);
}

static void SendeKurz(const char *json)
{
  esp_now_send(receiverAddress, (const uint8_t *)json, strlen(json));
}

void ListeAnfordern(uint32_t stand)
{
  char json[32];
  snprintf(json, sizeof(json), "{\"id\":6,\"v\":%lu}", (unsigned long)stand);
  SendeKurz(json);
}

void NothaltSenden()
{
  for (int i = 0; i < 3; i++) { SendeKurz("{\"id\":7}"); delay(10); }   // lieber dreimal
}

esp_now_peer_info_t peerInfo;
bool espNowConnected = false;

// Ziel-MAC: Standardwert, wird beim Start ggf. aus NVS überschrieben (SetupNVS)
uint8_t receiverAddress[6] = {0x48, 0xCA, 0x43, 0x9A, 0x51, 0x90};


void SetupESP_NOW()
{
  // Setze den ESP32 als Wi-Fi Station
  WiFi.mode(WIFI_STA);
  ReichweiteProtokoll();


  // Initialisiere ESP-NOW
  if (esp_now_init() != ESP_OK) 
  {
    //Serial.println("Fehler beim Initialisieren von ESP-NOW");
    espNowConnected = false;
    return;
  }  

  // Registriere den Callback für das Senden von Daten
  esp_now_register_send_cb(OnDataSent);   
  esp_now_register_recv_cb(OnDataRecv);
  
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
  ReichweiteRate(peerInfo.peer_addr);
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
  ReichweiteRate(peerInfo.peer_addr);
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