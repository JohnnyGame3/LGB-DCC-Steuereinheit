#include "Anzeige.h"

#include <Preferences.h>   // ← NEU (falls nicht schon via includes)
#include <WiFi.h>          // ← NEU für WiFi.macAddress()


int letzteDisplayGeschw = 0;

// ─── Layout (Display 320 x 170, drei Zeilen, Trennlinien bei y=ZEILE_H und y=2*ZEILE_H) ───
static const int ZEILE_H = TFT_HOEHE / 3;          // Höhe einer Zeile (56)
static const int ZEILE1  = 0;                      // Oberkante Zeile 1
static const int ZEILE2  = ZEILE_H + 1;            // Oberkante Zeile 2
static const int ZEILE3  = ZEILE_H * 2 + 1;        // Oberkante Zeile 3

// Standardanzeige: Y-Positionen
static const int Y_WEICHE_NAME   = ZEILE1 + 15;    // Weichen-/Signalname
static const int Y_WEICHE_STATUS = ZEILE1 + 29;    // Weichen-/Signalstatus
static const int Y_EINSTELLUNGEN = ZEILE1 + 5;     // Text "Einstellungen"
static const int Y_GESCHW_28     = ZEILE1 + 20;    // Geschwindigkeit (28 Stufen, Textgröße 3)
static const int Y_GESCHW_126    = ZEILE1 + 24;    // Geschwindigkeit (126 Stufen, Textgröße 2)
static const int Y_GESCHW_LABEL  = ZEILE1 + 24;    // "Geschw.:"
static const int Y_UEBERSCHRIFT  = ZEILE2 + 4;     // "Lok / Fav 1 / Fav 2 / Zusatz"
static const int Y_LOK1_NAME     = ZEILE2 + 24;    // Lok 1: Namen
static const int Y_LOK1_STATUS   = ZEILE2 + 40;    // Lok 1: Ein/Aus
static const int Y_LOK2_NAME     = ZEILE3 + 18;    // Lok 2: Namen
static const int Y_LOK2_STATUS   = ZEILE3 + 34;    // Lok 2: Ein/Aus

// Auswahlmenüs (Weiche/Lok/Zusatz ändern): vorheriger / aktueller / nächster Eintrag
static const int MENUE_OBEN_Y    = ZEILE1 + (ZEILE_H - 16) / 2;   // Textgröße 2
static const int MENUE_MITTE_Y   = ZEILE2 + (ZEILE_H - 24) / 2;   // Textgröße 3
static const int MENUE_UNTEN_Y   = ZEILE3 + (ZEILE_H - 16) / 2;   // Textgröße 2


int w1 = 1;      // Weiche/Signal Pos 1 (Oben Links)
int w2 = 2;      // Weiche/Signal Pos 2 (Oben Rechts)
int l1 = 1;      // Lok 1 (Mitte, Links/Mitte/Rechts)
int l2 = 2;      // Lok 2 (Unten, Links/Mitte/Rechts)
int l1z = 3;     // Lok 1 Zusatzfunktion (Mitte Rechts)
int l2z = 3;     // Lok 1 Zusatzfunktion (Unten Rechts)

bool w1s = false;
bool w2s = false;   
bool l1F1s = false;
bool l1F2s = false;
bool l1Zs = false;
bool l2F1s = false;
bool l2F2s = false;
bool l2Zs = false;

bool testAktualisierung = false;

//Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);


void SetupDisplay() 
{
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, LOW);
  delay(50);
  digitalWrite(TFT_RST, HIGH);
  delay(150);

  tft.init(TFT_HOEHE, TFT_BREITE);
  tft.setSPISpeed(40000000);       // bei Bildfehlern auf 20000000 senken
  tft.setRotation(1);
  tft.fillScreen(SCHWARZ);
  tft.setTextColor(WEISS);
}


//Methode zur Berechnung eines zyklischen Indexes innerhalb eines bestimmten Bereichs.
int getWrappedIndex(int aktuellerIndex, int offset, int minIndex, int maxIndex) 
{
    // Berechne den neuen Index durch Addition des Offsets
    int newIndex = aktuellerIndex + offset;

    // Falls der neue Index den maximalen Wert überschreitet, setze ihn auf den minimalen Wert
    if (newIndex > maxIndex) newIndex = minIndex;

    // Falls der neue Index kleiner als der minimale Wert ist, setze ihn auf den maximalen Wert
    if (newIndex < minIndex) newIndex = maxIndex;

    // Gib den berechneten Index zurück
    return newIndex;
}



// Methode um das Auswahl-Menü Vor Zu Zeichnen
void MenueVorZeichnen(uint16_t trennLinienFarbe)
{
  tft.fillRect(0, ZEILE1, TFT_BREITE, ZEILE_H, SCHWARZ);
  tft.drawLine(0, ZEILE_H, TFT_BREITE, ZEILE_H, trennLinienFarbe);                 // Trennlinie 1 (Horizontal)

  tft.fillRect(0, ZEILE2, TFT_BREITE, ZEILE_H - 1, SCHWARZ);
  tft.drawLine(0, ZEILE_H * 2, TFT_BREITE, ZEILE_H * 2, trennLinienFarbe);         // Trennlinie 2 (Horizontal)

  tft.fillRect(0, ZEILE3, TFT_BREITE, TFT_HOEHE - ZEILE3, SCHWARZ);
}


// Methode zur Anzeige eines Textes an einer bestimmten Position mit variabler Farbe.
void DruckeTextMitFarbe(int x, int y, const char* text, bool bedingung) 
{
  // Setze den Cursor an die gewünschte Position
  tft.setCursor(x, y);

  // Wähle die Textfarbe basierend auf der Bedingung
  // Falls "bedingung" true ist → ROT, sonst → WEISS
  if(bedingung) {tft.setTextColor(ROT);}

  // Drucke den Text auf das Display
  tft.print(text);

  // Setze die Textfarbe zurück auf Weiß (Standard)
  tft.setTextColor(WEISS);
}



// Methode zur Anzeige eines Status an einer bestimmten Position auf dem Display.
void StatusAnzeigen(int x, int y, const char* text1, const char* text2, bool status)
{
  // Setze den Cursor an die gewünschte Position
  tft.setCursor(x, y);

  // Lösche vorherigen Text, indem beide möglichen Werte in schwarzer Farbe gezeichnet werden
  tft.setTextColor(SCHWARZ);
  tft.print(text1);
  tft.setCursor(x, y);
  tft.print(text2);

  // Setze den Cursor erneut für die finale Anzeige
  // Falls "bedingung" true ist → ROT, sonst → WEISS
  tft.setTextColor(status ? GRUEN : ROT);
  tft.setCursor(x, y);

  // Zeige den aktuellen Status an
  tft.print(status ? text1 : text2);
  tft.setTextColor(WEISS);
}


void ErsteLokZeile()
{ 
  if(geschwLok1Aktiv){tft.setTextColor(GRUEN);}  // Andert die Textfarbe auf Grün wenn die lok angewählt ist
  DruckeTextMitFarbe(0, Y_LOK1_NAME, lokCharArray[l1][0], auswahlHauptAnzeige == 4); 

  DruckeTextMitFarbe((80*3)+3, Y_LOK1_NAME, lokCharArray[l1][l1z], auswahlHauptAnzeige == 1); 
}

void ZweiteLokZeile()
{
  if(geschwLok2Aktiv){tft.setTextColor(GRUEN);}  // Andert die Textfarbe auf Grün wenn die lok angewählt ist
  DruckeTextMitFarbe(0, Y_LOK2_NAME, lokCharArray[l2][0], auswahlHauptAnzeige == 3); 

  DruckeTextMitFarbe((80*3)+3, Y_LOK2_NAME, lokCharArray[l2][l2z], auswahlHauptAnzeige == 0); 
}


void EinstellungAnzeige()
{
  DruckeTextMitFarbe(120, Y_EINSTELLUNGEN, "Einstellungen", auswahlHauptAnzeige == 6);
}


void GeschwindigkeitAnzeigen()
{
  if(geschwAktuell != letzteDisplayGeschw)
  {
    tft.fillRect(180, Y_GESCHW_28, 56, 26, SCHWARZ);   // alten Wert löschen
    letzteDisplayGeschw = geschwAktuell;
  }
  if(geschwStufen == 28)
  {
    tft.setCursor(180, Y_GESCHW_28);
    tft.setTextSize(3);
  }
  if(geschwStufen == 126)
  {
    tft.setCursor(182, Y_GESCHW_126);
    tft.setTextSize(2);
  }
  tft.print(letzteDisplayGeschw);
  tft.setTextSize(1);
}

void LokFunktionenAnzeigen(int x, int y, bool status1, bool status2, bool statusZ) 
{
  StatusAnzeigen(x, y, "Ein", "Aus", status1);
  StatusAnzeigen(x + 80, y, "Ein", "Aus", status2);
  StatusAnzeigen(x + 160, y, "Ein", "Aus", statusZ);
}

void StandardAnzeigeVorZeichnen()
{

  MenueVorZeichnen(CYAN);

  // Trennlinie 1 (Vertikal (Links))
  tft.drawLine(80,0,80,TFT_HOEHE,CYAN);

  // Trennlinie 2 (Vertikal (Rechts))
  tft.drawLine(240,0,240,TFT_HOEHE,CYAN);

  // Trennlinie 3 (Vertikal (Mitte))
  tft.drawLine(160,ZEILE_H,160,TFT_HOEHE,CYAN);


  // Text "Geschw.: " schreiben
  tft.setTextColor(WEISS);
  tft.setTextSize(2);
  tft.setCursor(85, Y_GESCHW_LABEL);
  tft.print("Geschw.:");


  // Überschriften schreiben
  tft.setCursor(0, Y_UEBERSCHRIFT);
  tft.print("Lok");

  tft.setCursor(80 + 3, Y_UEBERSCHRIFT);
  tft.print("Fav 1");

  tft.setCursor((80 * 2) + 3, Y_UEBERSCHRIFT);
  tft.print("Fav 2");

  tft.setCursor((80 * 3) + 3, Y_UEBERSCHRIFT);
  tft.print("Zusatz");
  tft.setTextSize(1);

  // Lok 1 Funktionen mittig schreiben
  tft.setCursor(80 + 3, Y_LOK1_NAME);
  tft.println(lokCharArray[l1][1]);

  tft.setCursor((80 * 2) + 3, Y_LOK1_NAME);
  tft.println(lokCharArray[l1][2]);


  // Lok 2 Funktionen mittig schreiben
  tft.setCursor(80 + 3, Y_LOK2_NAME);
  tft.println(lokCharArray[l2][1]);

  tft.setCursor((80 * 2) + 3, Y_LOK2_NAME);
  tft.println(lokCharArray[l2][2]);
}

void StandardAnzeige()
{ 
  bool standardAnzeigeErsterZyklus = true;

  StandardAnzeigeVorZeichnen();

  while (imAuswahlMenue == false && !ListeBereit())
  {

    MenueRad();

    if(tasterLokAktivGedrueckt || standardAnzeigeErsterZyklus || auswahlHauptAnzeige != -1 || radInaktivEinzelAktualisierung)
    {
      if(standardAnzeigeErsterZyklus || auswahlHauptAnzeige != -1 || radInaktivEinzelAktualisierung)
      {
        DruckeTextMitFarbe(15, Y_WEICHE_NAME, weicheCharArray[w1], auswahlHauptAnzeige == 5); 

        DruckeTextMitFarbe((80*3)+14, Y_WEICHE_NAME, weicheCharArray[w2], auswahlHauptAnzeige == 2); 

        radInaktivEinzelAktualisierung = false;
      }

      //Zeile 2 Lok 1
      ErsteLokZeile();

      //Zeile 3 Lok 2
      ZweiteLokZeile();
      
      //Einstellungen
      EinstellungAnzeige();

      tasterLokAktivGedrueckt = false;
    }

    GeschwindigkeitAnzeigen();


    if(tasterBetaetigt || standardAnzeigeErsterZyklus)
    {
      //tft.setTextSize(2);
      // Zustand Weiche/Signal/... 1
      if(strncmp(weicheCharArray[w1], "Signal",6) == 0 && strlen(weicheCharArray[w1]) >= 6) // Wenn Weiche 1 ein Signal ist
      {
        StatusAnzeigen(29, Y_WEICHE_STATUS, "Ein", "Aus", w1s);
      }
      else
      {
        StatusAnzeigen(30, Y_WEICHE_STATUS, "/", "|", w1s);
      }

      
      // Zustand Weiche/Signal/... 2
      if (strncmp(weicheCharArray[w2], "Signal", 6) == 0 && strlen(weicheCharArray[w2]) >= 6) 
      {
        StatusAnzeigen(269, Y_WEICHE_STATUS, "Ein", "Aus", w2s);
      }
      else
      {
        StatusAnzeigen(270, Y_WEICHE_STATUS, "/", "|", w2s);
      }

      // LOK 1 Funktionen
      LokFunktionenAnzeigen(80 + 3, Y_LOK1_STATUS, l1F1s, l1F2s, l1Zs);

      // LOK 2 Funktionen
      LokFunktionenAnzeigen(80 + 3, Y_LOK2_STATUS, l2F1s, l2F2s, l2Zs);

      //tft.setTextSize(1);
      
      tasterBetaetigt = false;
    }

    standardAnzeigeErsterZyklus = false;
  }
}


int WeicheAendern(int arrayNr)
{
  int temp = arrayNr;
  int LetzterTemp = temp;
  startwertSetzen = false;

  MenueVorZeichnen(ROT);

  int arrayLaenge = Array1DLaenge(weicheCharArray);
  
  while (imAuswahlMenue)
  {
    if(temp != LetzterTemp)
    {
      
      tft.fillRect(0, MENUE_OBEN_Y - 1, TFT_BREITE, 18, SCHWARZ);
      tft.fillRect(0, MENUE_MITTE_Y - 1, TFT_BREITE, 26, SCHWARZ);
      tft.fillRect(0, MENUE_UNTEN_Y - 1, TFT_BREITE, 18, SCHWARZ);
      
      LetzterTemp = temp;
    }


    tft.setCursor(3,MENUE_OBEN_Y);
    tft.setTextSize(2);
    tft.println(weicheCharArray[getWrappedIndex(temp,-1,0,arrayLaenge)]);

    tft.setCursor(3,MENUE_MITTE_Y);
    tft.setTextSize(3);
    tft.println(weicheCharArray[temp]);
    tft.setTextSize(2);

    tft.setCursor(3,MENUE_UNTEN_Y);
    tft.println(weicheCharArray[getWrappedIndex(temp,1,0,arrayLaenge)]);
    tft.setTextSize(1);

    temp = EncoderEinlesen(0,arrayLaenge,temp);

    if(DebounceTaster(ROTARY_ENCODER_BUTTON_PIN, 10)) // MultiRad
    {
      imAuswahlMenue = false;

      tft.setTextColor(GRUEN);
      tft.setCursor(3,MENUE_MITTE_Y);
      tft.setTextSize(3);
      tft.println(weicheCharArray[temp]);
    }
  }
  return temp;

  
}


int LokAendern(int arrayNr)
{
  int temp = arrayNr;
  int LetzterTemp = temp;
  startwertSetzen = false;

  MenueVorZeichnen(ROT);

  while(imAuswahlMenue)  // Evtl. Aktualisierungs    zeit imAuswahlMenue
  {
    if(temp != LetzterTemp)
    {
      tft.fillRect(0, MENUE_OBEN_Y - 1, TFT_BREITE, 18, SCHWARZ);
      tft.fillRect(0, MENUE_MITTE_Y - 1, TFT_BREITE, 26, SCHWARZ);
      tft.fillRect(0, MENUE_UNTEN_Y - 1, TFT_BREITE, 18, SCHWARZ);
 
      LetzterTemp = temp;
    }


    tft.setCursor(3,MENUE_OBEN_Y);
    tft.setTextSize(2);
    tft.println(lokCharArray[getWrappedIndex(temp,-1,0,lokZeilenAnzahl)][0]);

    tft.setCursor(3,MENUE_MITTE_Y);
    tft.setTextSize(3);
    tft.println(lokCharArray[temp][0]);
    tft.setTextSize(2);

    tft.setCursor(3,MENUE_UNTEN_Y);
    tft.println(lokCharArray[getWrappedIndex(temp,1,0,lokZeilenAnzahl)][0]);
    tft.setTextSize(1);

    temp = EncoderEinlesen(0,lokZeilenAnzahl,temp);

    if(DebounceTaster(ROTARY_ENCODER_BUTTON_PIN, 10)) // MultiRad
    {
      imAuswahlMenue = false;

      tft.setTextColor(GRUEN);
      tft.setCursor(3,MENUE_MITTE_Y);
      tft.setTextSize(3);
      tft.println(lokCharArray[temp][0]);
    }
  }
  return temp;
}


int ZusatzAendern(int lokNr, int arrayNr)
{
  int temp = arrayNr;
  int LetzterTemp = temp;
  startwertSetzen = false;

  MenueVorZeichnen(ROT);

  while(imAuswahlMenue)  // Evtl. Aktualisierungs    zeit imAuswahlMenue
  {
    if(temp != LetzterTemp)
    {
      tft.fillRect(0, MENUE_OBEN_Y - 1, TFT_BREITE, 18, SCHWARZ);
      tft.fillRect(0, MENUE_MITTE_Y - 1, TFT_BREITE, 26, SCHWARZ);
      tft.fillRect(0, MENUE_UNTEN_Y - 1, TFT_BREITE, 18, SCHWARZ);
      LetzterTemp = temp;
    }

    // Curser und Feld Hintergrund Schwartz
    tft.setCursor(3,MENUE_OBEN_Y);
    tft.setTextSize(2);
    tft.println(lokCharArray[lokNr][getWrappedIndex(temp,-1,3,(MAX_SPALTEN_LOK/2)-3)]);

    tft.setCursor(3,MENUE_MITTE_Y);
    tft.setTextSize(3);
    tft.println(lokCharArray[lokNr][temp]);
    tft.setTextSize(2);

    tft.setCursor(3,MENUE_UNTEN_Y);
    tft.println(lokCharArray[lokNr][getWrappedIndex(temp,1,3,(MAX_SPALTEN_LOK/2)-3)]);
    tft.setTextSize(1);

   
    temp = EncoderEinlesen(3,(MAX_SPALTEN_LOK/2)-3,temp);

    if(DebounceTaster(ROTARY_ENCODER_BUTTON_PIN, 10)) // MultiRad
    {
      imAuswahlMenue = false;

      tft.setTextColor(GRUEN);
      tft.setCursor(3,MENUE_MITTE_Y);
      tft.setTextSize(3);
      tft.println(lokCharArray[lokNr][temp]);
    }
  }
  return temp;
}

// Methode um Destzustellen ob man im Auswahlmenü ist oder nicht 
void DisplayAnzeignAuswahl()
{
  ListeAnwenden();      // neue Liste von der Zentrale übernehmen, danach wird alles neu gezeichnet

  if((auswahlHauptAnzeige != -1) && (imAuswahlMenue == true)) // Hier muss noch etwas für den Encoder Taster rein
  {
    switch (auswahlHauptAnzeige)
    {
      case 6:
        EinstellungenMenu();                              
        break;   // ← NEU
      case 5:
        w1 = WeicheAendern(w1);
        break;
      case 4:
        l1F1s = false;
        l1F2s = false;
        l1Zs = false;
        l1 = LokAendern(l1);
        break;
      case 3:
        l2F1s = false;
        l2F2s = false;
        l2Zs = false;
        l2 = LokAendern(l2);;
        break;
      case 2:     
        w2 = WeicheAendern(w2);
        break;
      case 1:
        l1Zs = false;
        l1z = ZusatzAendern(l1,l1z);
        break;
      case 0:
        l2Zs = false;
        l2z = ZusatzAendern(l2,l2z);
        break;
      default:
        break;
   }
  }
  else
  {
    StandardAnzeige();
  }
}

// ─── Hilfsfunktionen Ziel-MAC ──────────────────────────────────────────
static String MacZuString(const uint8_t *m)
{
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(buf);
}

static int  MacNibbleLesen(const uint8_t *m, int pos) { return (pos % 2 == 0) ? (m[pos / 2] >> 4) : (m[pos / 2] & 0x0F); }
static void MacNibbleSetzen(uint8_t *m, int pos, int v)
{
  if (pos % 2 == 0) m[pos / 2] = (m[pos / 2] & 0x0F) | (v << 4);
  else              m[pos / 2] = (m[pos / 2] & 0xF0) | v;
}

// Statischer Teil der Bearbeitungsmaske (Vollbild 320x170), nur einmal zeichnen
static void ZeichneMacEditRahmen()
{
  tft.fillScreen(SCHWARZ);

  // Zeile 1: Titel
  tft.setTextSize(3);
  tft.setTextColor(WEISS);
  tft.setCursor(7, ZEILE1 + (ZEILE_H - 24) / 2);
  tft.print("Ziel-MAC aendern");

  tft.drawLine(0, ZEILE_H,     TFT_BREITE, ZEILE_H,     ROT);   // Trennlinie 1
  tft.drawLine(0, ZEILE_H * 2, TFT_BREITE, ZEILE_H * 2, ROT);   // Trennlinie 2

  // Zeile 3: Bedienhilfe
  tft.setTextSize(2);
  tft.setCursor(7, ZEILE3 + 8);
  tft.print("Drehen: Wert");
  tft.setCursor(7, ZEILE3 + 30);
  tft.print("Klick:  weiter / fertig");
}

// Dynamischer Teil (Zeile 2): MAC (Größe 3 = 17 Zeichen * 18 px = 306 px), aktive Stelle grün + Unterstrich
static void ZeichneMacEdit(const uint8_t *m, int pos)
{
  const int X0 = 7;
  const int Y  = ZEILE2 + 4;

  tft.fillRect(0, ZEILE2, TFT_BREITE, ZEILE_H - 1, SCHWARZ);   // Zeile 2 leeren (ohne Trennlinien)

  tft.setTextSize(3);
  tft.setCursor(X0, Y);
  int nibble = 0;
  for (int b = 0; b < 6; b++)
  {
    for (int h = 0; h < 2; h++)
    {
      tft.setTextColor(nibble == pos ? GRUEN : WEISS);
      tft.print("0123456789ABCDEF"[MacNibbleLesen(m, nibble)]);
      nibble++;
    }
    if (b < 5) { tft.setTextColor(WEISS); tft.print(':'); }
  }

  // Unterstrich unter aktiver Stelle
  int zeichenIdx = pos + pos / 2;                      // Doppelpunkte mitzählen
  tft.fillRect(X0 + zeichenIdx * 18, Y + 26, 16, 3, GRUEN);

  // Stellenzähler
  tft.setTextSize(2);
  tft.setTextColor(WEISS);
  tft.setCursor(X0, Y + 33);
  tft.printf("Stelle %d / 12", pos + 1);
}

// Ziel-MAC Ziffer für Ziffer einstellen. Nach der 12. Ziffer wird gespeichert.
static void ZielMacBearbeiten()
{
  uint8_t neu[6];
  memcpy(neu, receiverAddress, 6);

  int pos = 0;
  int wert = MacNibbleLesen(neu, pos);
  startwertSetzen = false;
  ZeichneMacEditRahmen();
  ZeichneMacEdit(neu, pos);

  while (true)
  {
    int n = EncoderEinlesen(0, 15, wert);
    if (n != wert)
    {
      wert = n;
      MacNibbleSetzen(neu, pos, wert);
      ZeichneMacEdit(neu, pos);
    }

    if (DebounceTaster(ROTARY_ENCODER_BUTTON_PIN, 10))
    {
      pos++;
      if (pos >= 12) break;                 // fertig
      wert = MacNibbleLesen(neu, pos);
      startwertSetzen = false;              // Encoder auf Wert der nächsten Stelle setzen
      ZeichneMacEdit(neu, pos);
    }
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }

  memcpy(receiverAddress, neu, 6);
  SpeichernZielMac();       // in NVS sichern
  ZielMacUebernehmen();     // ESP-NOW Peer umstellen
  tft.fillScreen(SCHWARZ);  // Hauptbild wird danach neu gezeichnet
}

// ─── Einstellungen-Menu ────────────────────────────────────────────────
void EinstellungenMenu()
{
  const int OPT_28      = 0;
  const int OPT_126     = 1;
  const int OPT_MAC     = 2;
  const int OPT_ZURUECK = 3;
  const int OPT_COUNT   = 4;

  int aktiv = OPT_28;          // Start-Auswahl
  startwertSetzen = false;
  MenueVorZeichnen(ROT);

  String mac = MacZuString(receiverAddress);   // aktuelle Ziel-MAC

  zeichneEinstellungen(aktiv, mac);

  while (imAuswahlMenue)
  {
    int neu = EncoderEinlesen(0, OPT_COUNT - 1, aktiv);
    if (neu != aktiv)
    {
      aktiv = neu;
      zeichneEinstellungen(aktiv, mac);
    }

    if (DebounceTaster(ROTARY_ENCODER_BUTTON_PIN, 10))
    {
      switch (aktiv)
      {
        case OPT_28:
          geschwStufen = 28;
          SpeichernStufen();
          imAuswahlMenue = false;
          break;
        case OPT_126:
          geschwStufen = 126;
          SpeichernStufen();
          imAuswahlMenue = false;
          break;
        case OPT_MAC:
          ZielMacBearbeiten();      // blockiert bis alle 12 Stellen gesetzt sind
          imAuswahlMenue = false;
          break;
        case OPT_ZURUECK:
          imAuswahlMenue = false;
          break;
      }
    }
  }
}


// ─── Zeichnen (aufgerufen nur wenn sich die Auswahl ändert) ───────────
// Aufbau (320x170, drei Zeilen):
//   Zeile 1: Ziel-MAC + "Ziel-MAC aendern"
//   Zeile 2: Stufen 28 / 126
//   Zeile 3: Zurueck
void zeichneEinstellungen(int aktiv, const String &mac)
{
  // ── Zeile 1: aktuelle Ziel-MAC + Aendern-Eintrag ──
  tft.fillRect(0, ZEILE1, TFT_BREITE, ZEILE_H, SCHWARZ);

  tft.setTextColor(WEISS);
  tft.setTextSize(1);
  tft.setCursor(3, ZEILE1 + 11);
  tft.print("Ziel-MAC:");
  tft.setTextSize(1);
  tft.setCursor(60, ZEILE1 + 11);
  tft.print(mac);

  tft.setTextColor(aktiv == 2 ? GRUEN : WEISS);
  tft.setCursor(3, ZEILE1 + 32);
  tft.print("Ziel-MAC aendern");

  // ── Zeile 2: Stufen ──
  tft.fillRect(0, ZEILE2, TFT_BREITE, ZEILE_H - 1, SCHWARZ);
  tft.setTextSize(3);
  tft.setCursor(3, ZEILE2 + (ZEILE_H - 24) / 2);

  tft.setTextColor(WEISS);
  tft.print("Stufen:");

  tft.setTextColor(aktiv == 0 ? GRUEN : WEISS);
  tft.print("  28");

  tft.setTextColor(aktiv == 1 ? GRUEN : WEISS);
  tft.print("  126");

  // ── Zeile 3: Zurück (rot wenn aktiv, sonst weiß) ──
  tft.fillRect(0, ZEILE3, TFT_BREITE, TFT_HOEHE - ZEILE3, SCHWARZ);
  tft.setTextSize(3);
  tft.setTextColor(aktiv == 3 ? GRUEN : WEISS);
  tft.setCursor(3, ZEILE3 + (ZEILE_H - 24) / 2);
  tft.print("<-- Zurueck");
}