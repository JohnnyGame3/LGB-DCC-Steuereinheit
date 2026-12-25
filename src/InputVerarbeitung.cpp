#include "InputVerarbeitung.h"
#include "Schlafen.h"
#include "Liste.h"
#include <Preferences.h>   // ← NEU

bool imAuswahlMenue = false; 

bool geschwLok1Aktiv = false;
bool geschwLok2Aktiv = false;
bool lok1Richtung = true;
bool lok2Richtung = true;
bool tasterBetaetigt = false;
bool tasterLokAktivGedrueckt = false;

int geschwAktuell = 0;
int geschwLok1 = 0;
int geschwLok2 = 0;

// ← NEU: Geschwindigkeitsstufen (28 oder 128)
int geschwStufen = 28;

// ← NEU: NVS laden / speichern
void SetupNVS()
{
  Preferences prefs;
  prefs.begin("steuerung", false);          // read-only = false (schreibzugriff)
  int saved = prefs.getInt("geschwStufen", 28);
  if (saved == 126) geschwStufen = 126;
  else              geschwStufen = 28;      // Default 28
  // Ziel-MAC laden (nur wenn gültig 6 Bytes gespeichert sind)
  if (prefs.getBytesLength("zielMac") == 6)
    prefs.getBytes("zielMac", receiverAddress, 6);
  prefs.end();
  Serial.printf("NVS: Stufen = %d\n", geschwStufen);
  Serial.printf("NVS: Ziel-MAC = %02X:%02X:%02X:%02X:%02X:%02X\n",
                receiverAddress[0], receiverAddress[1], receiverAddress[2],
                receiverAddress[3], receiverAddress[4], receiverAddress[5]);
}

void SpeichernStufen()
{
  Preferences prefs;
  prefs.begin("steuerung", false);
  prefs.putInt("geschwStufen", geschwStufen);
  prefs.end();
  Serial.printf("NVS: Stufen gesichert = %d\n", geschwStufen);
}

void SpeichernZielMac()
{
  Preferences prefs;
  prefs.begin("steuerung", false);
  prefs.putBytes("zielMac", receiverAddress, 6);
  prefs.end();
  Serial.println("NVS: Ziel-MAC gesichert");
}

#pragma region // Encoder

//instead of changing here, rather change numbers above
AiEsp32RotaryEncoder rotaryEncoder = AiEsp32RotaryEncoder(ROTARY_ENCODER_A_PIN, ROTARY_ENCODER_B_PIN, ROTARY_ENCODER_BUTTON_PIN, ROTARY_ENCODER_VCC_PIN, ROTARY_ENCODER_STEPS);

// Funktion zum Einlesen des Encoder-Wertes
int EncoderEinlesen(int minValue, int maxValue, int startWert)
{
  rotaryEncoder.setBoundaries(minValue, maxValue, true); // Grenzen für den Encoder setzen (0 bis maxValue, mit Überlauf/Unterlauf)

  if (!startwertSetzen) 
  {
    rotaryEncoder.setEncoderValue(startWert);  // Startwert nur einmal setzen
    startwertSetzen = true;  // Setzen des Flags, um den Startwert nur einmal zu setzen
  }

  if (rotaryEncoder.encoderChanged()) // Überprüfen, ob sich der Encoder-Wert geändert hat
  {
    return rotaryEncoder.readEncoder(); // Den aktuellen Encoder-Wert zurückgeben
  }

  return startWert;  // Falls keine Änderung, Startwert zurückgeben
}

// Interrupt Service Routine (ISR) für den Encoder
//void IRAM_ATTR readEncoderISR()
void readEncoderISR()    // Header: ohne IRAM_ATTR
{
  rotaryEncoder.readEncoder_ISR();  // Den Encoder-Wert in der ISR aktualisieren
}

bool EncoderButtonGedrueckt()
{
  return rotaryEncoder.isEncoderButtonClicked();
}

// Funktion zur Initialisierung des Encoders
void SetupEncoder()
{
  pinMode(ROTARY_ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ROTARY_ENCODER_B_PIN, INPUT_PULLUP);
  rotaryEncoder.begin();  // Encoder starten
  rotaryEncoder.setup(readEncoderISR);  // Interrupt für den Encoder einrichten
  rotaryEncoder.setAcceleration(0);  // Beschleunigung für den Encoder setzen (Wert bestimmt die Reaktionsgeschwindigkeit)
  //rotaryEncoder.isEncoderButtonClicked();
}

#pragma endregion

struct TasterStatus 
{
  unsigned long lastPressTime;
  bool buttonLock;
};

TasterStatus taster[ANZAHL_TASTER];


// Methoder zum Debouncen der Taster sie gibt einen true Zurück wenn der Taster betätigt wurde
bool DebounceTaster(int pin, int index) 
{
  unsigned long currentTime = millis();
  bool currentButtonState = digitalRead(pin); 

  // Wenn der Taster gedrückt wurde und nicht gesperrt ist
  if (currentButtonState == LOW && !taster[index].buttonLock) 
  {
    if (currentTime - taster[index].lastPressTime > DEBOUNCE_ZEIT) 
    {
      taster[index].lastPressTime = currentTime;
      taster[index].buttonLock = true; // Sperrt erneute Erkennung bis Loslassen
      return true;
    }
  }

  // Wenn der Taster losgelassen wird, Lock zurücksetzen
  if (currentButtonState == HIGH) 
  {
    taster[index].buttonLock = false;
  }

  return false;
}

  int deadZone = 200; // Totzone
  int offset = -280;    // Offset für den Nullpunkt (nach rechts verschoben)
  int nullpunkt = 2048 + offset; // Neuer Nullpunkt mit Offset

  
int PotiEinlesen(int pin)
{
  //adcAttachPin(pin); // Stellt sicher, dass der ADC richtig genutzt wird
  const int messungen = 10; // Anzahl der Messungen zur Mittelung
  int summe = 0;
  
  for (int i = 0; i < messungen; i++) 
  {
    summe += analogRead(pin);
    delay(2); // Kurze Verzögerung, um Rauschen zu minimieren
  }
  
  int potiWert = summe / messungen; // Mittelwert berechnen
  
  int speed;
  
  if (potiWert >= (nullpunkt - deadZone) && potiWert <= (nullpunkt + deadZone)) 
  {
    speed = 0;
  } 
  else if (potiWert > (nullpunkt + deadZone)) 
  {
    speed = map(potiWert, nullpunkt + deadZone, 4095, 0, -geschwStufen);
  }
  else 
  {
    speed = map(potiWert, 0, nullpunkt - deadZone, geschwStufen, 0);
  }
  
  return speed;
}



// Encoder-Taster lange halten = Nothalt für alle Loks
static bool nothaltSperre = false;
static const unsigned long NOTHALT_MS = 1000;

static void NothaltPruefen()
{
  static unsigned long seit = 0;
  static bool ausgeloest = false;

  if (digitalRead(ROTARY_ENCODER_BUTTON_PIN) != LOW) { seit = 0; ausgeloest = false; }
  else if (!seit) seit = millis();
  else if (!ausgeloest && millis() - seit >= NOTHALT_MS)
  {
    ausgeloest = true;
    NothaltSenden();
    geschwLok1 = geschwLok2 = 0;
    geschwLok1Aktiv = geschwLok2Aktiv = false;
    nothaltSperre = true;
    imAuswahlMenue = false;            // ein durch den Druck geöffnetes Menü schließen
    tasterLokAktivGedrueckt = true;    // Loknamen neu zeichnen (nicht mehr grün)
  }
  if (nothaltSperre && geschwAktuell == 0) nothaltSperre = false;
}

#pragma region // Loks Geschwindigkeit
// Hilfsfunktion zum Setzen von Geschwindigkeit und Richtung
void UpdateLok(int &geschwLok, bool &geschwLokAktiv, bool &lokRichtung, int lokAdresse[1], LOK &lok, int geschwAktuell) 
{
  if (nothaltSperre) return;    // nach Nothalt erst das Poti in die Mitte drehen
  if((geschwLok != geschwAktuell) && (geschwLokAktiv == true)) // Wenn die Eingestellte Geschwindigkeit sich verändert hat und die Lok Aktiv gewählt wurde
  {
    geschwLok = geschwAktuell;  // Setzt die Geschwindigkeit der Lok auf die Aktuelle geschwindigkeit
    
    if(geschwAktuell < 0)   // Wenn geschwindigkeit Kleiner 0 
    {
      geschwLok = (geschwLok * -1); // Entfernt das Minus der geschwindigkeit
      lokRichtung = false;   // Setzt die richtung auf false (Rückwärts)
    }
    else if(geschwAktuell > 0)   // Wenn geschwindigkeit größer 0
    {
      lokRichtung = true;    // Setzt die richtung auf true (Vorwärts)
    }
    // Wenn geschwAktuell == 0 -> Richtung bleibt wie zuvor

    lok.lok = lokAdresse[0]; // Legt die Adresse der Lok fest
    lok.speed = geschwLok;
    lok.richtung = lokRichtung;
    SerialisierenUndSenden(lok);  // Daten der Lok senden
    
    geschwLok = geschwAktuell; // Setzt die Geschwindigkeit der Lok erneut auf die Aktuelle geschwindigkeit um evtl minus werte erneut zu setzen
  }
}
  
#pragma endregion

#pragma region // Weichen
// Hilfsfunktion für Weichen
void ToggleWeiche(bool &zustand, WEICHE &weiche, int weicheAdresse, int taster, int debounceIndex) {
  if(DebounceTaster(taster, debounceIndex)) {
    zustand = !zustand;
    weiche.weiche = weicheAdresse;   // Ändert die Adresse der Weiche
    weiche.zustand = zustand;        // Ändert den Zustand
    SerialisierenUndSenden(weiche);  // Daten senden
    tasterBetaetigt = true;
  }
}
#pragma endregion

  #pragma region // Lok Funktion
// Hilfsfunktion für Lok-Funktionen
void ToggleLokFunktion(bool &zustand, LOK &lok, int lokArray[], int funktionIndex, int taster, int debounceIndex) {
  if(DebounceTaster(taster, debounceIndex)) {
    zustand = !zustand;
    lok.lok = lokArray[0];          // Adresse der Lok
    lok.funktion = lokArray[funktionIndex]; 
    lok.zustand = zustand;          // Favorit/ Zusatz an/aus
    SerialisierenUndSenden(lok);    // Daten senden
    tasterBetaetigt = true;
  }
}
#pragma endregion


// Erkennt die Tastereingabe und sendet die neuen Funktions/Geschw. Befehle
void EingabeErkennen()
{
  geschwAktuell = PotiEinlesen(POTI); // Poti wert wird eingelesen und in -28 bis 28 umgewandelt
  
  SchlafenPruefen();      // neu
  NothaltPruefen();
  ListeTick();

  #pragma region // Weichen
  ToggleWeiche(w1s, weiche1, weicheIntArray[w1], TASTER_W1, 0);   // Weiche 1
  ToggleWeiche(w2s, weiche2, weicheIntArray[w2], TASTER_W2, 1);   // Weiche 2
  #pragma endregion

  #pragma region // Lok 1 Funktion
    ToggleLokFunktion(l1F1s, lok1, intArray[l1], 1, TASTER_LOK1_F1, 2); // Favorit 1
    ToggleLokFunktion(l1F2s, lok1, intArray[l1], 2, TASTER_LOK1_F2, 3); // Favorit 2
    ToggleLokFunktion(l1Zs,  lok1, intArray[l1], l1z, TASTER_LOK1_Z, 4); // Zusatz

    if(DebounceTaster(TASTER_LOK1_AKTIV, 5)) // Lok 1 Geschwindigkeit Aktivieren/Deaktivieren 
    {
      geschwLok1Aktiv = !geschwLok1Aktiv;
      tasterLokAktivGedrueckt = true;
    }
  #pragma endregion

  #pragma region // Lok 2 Funktion
    ToggleLokFunktion(l2F1s, lok2, intArray[l2], 1, TASTER_LOK2_F1, 6); // Favorit 1
    ToggleLokFunktion(l2F2s, lok2, intArray[l2], 2, TASTER_LOK2_F2, 7); // Favorit 2
    ToggleLokFunktion(l2Zs,  lok2, intArray[l2], l2z, TASTER_LOK2_Z, 8); // Zusatz

    if(DebounceTaster(TASTER_LOK2_AKTIV, 9)) // Lok 2 Geschwindigkeit Aktivieren/Deaktivieren 
    {
      geschwLok2Aktiv = !geschwLok2Aktiv;
      tasterLokAktivGedrueckt = true;
    }
  #pragma endregion
     
  UpdateLok(geschwLok1, geschwLok1Aktiv, lok1Richtung, intArray[l1], lok1, geschwAktuell); // Lok 1
  UpdateLok(geschwLok2, geschwLok2Aktiv, lok2Richtung, intArray[l2], lok2, geschwAktuell); // Lok 2
}




#pragma region // Encoder (Menü Rad)

// Pins für den Encoder definieren
#define PIN_CLK  32  // Signal A
#define PIN_DT   33  // Signal B
#define PIN_SW   25  // Taster

// Zustandsvariablen
unsigned long lastTurnTime = 0; // Zeitstempel der letzten Drehung
const unsigned long timeout = 5000; // Zeitlimit für Inaktivität (in ms)


bool startwertSetzen = false;  // Flag zum Setzen des Startwerts
int auswahlHauptAnzeige = -1;
int alterEncoderWert = 0;
bool radInaktivEinzelAktualisierung = false;

void MenueRad() 
{
  unsigned long currentTime = millis();

  if (!imAuswahlMenue) 
  {
    auswahlHauptAnzeige = EncoderEinlesen(0, 6, auswahlHauptAnzeige);  // ← WAR: 0,5

    // Wenn der Encoder-Wert sich geändert hat
  if(auswahlHauptAnzeige != alterEncoderWert)
  {
    lastTurnTime = millis();
    alterEncoderWert = auswahlHauptAnzeige;
  }

    // Wenn der Encoder 5 Sekunden lang nicht gedreht wurde
    if ((auswahlHauptAnzeige != -1) && (currentTime - lastTurnTime > timeout)) 
    {
      auswahlHauptAnzeige = -1; // Setze auswahlHauptAnzeige auf 0
      startwertSetzen = false;
      radInaktivEinzelAktualisierung = true;
    }
  }
  else
  {
    // Logik für den Fall, dass im Auswahlmenü
  }

 // ← WAR: 0,5
  // Wenn der Taster gedrückt wird, gehe ins Auswahlmenü
  if ((auswahlHauptAnzeige >= 0 && auswahlHauptAnzeige <= 6) && DebounceTaster(ROTARY_ENCODER_BUTTON_PIN, 10))
  {
    imAuswahlMenue = true;
  }
}
#pragma endregion