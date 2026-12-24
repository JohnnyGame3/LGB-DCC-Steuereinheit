#include "Schlafen.h"
#include "defines.h"
#include "ESPNowSenden.h"
#include "Anzeige.h"
#include <WiFi.h>
#include <esp_sleep.h>
#include <driver/gpio.h>

extern Adafruit_ST7789 tft;

// GPIO für die Display-Beleuchtung (BL/LED). -1 = nicht angeschlossen
static const int TFT_BL = -1;          // z.B. 21, wenn BL dorthin verdrahtet ist

static const int WECK_PINS[] = {
  TASTER_W1, TASTER_W2,
  TASTER_LOK1_F1, TASTER_LOK1_F2, TASTER_LOK1_Z, TASTER_LOK1_AKTIV,
  TASTER_LOK2_F1, TASTER_LOK2_F2, TASTER_LOK2_Z, TASTER_LOK2_AKTIV,
  ROTARY_ENCODER_BUTTON_PIN
};

static unsigned long letzteAktivitaet = 0;

static bool TasterGedrueckt()
{
  for (int pin : WECK_PINS)
    if (digitalRead(pin) == LOW) return true;
  return false;
}

void SetupSchlafen()
{
  if (TFT_BL >= 0)
  {
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    gpio_sleep_sel_dis((gpio_num_t)TFT_BL);    // Pegel im Schlaf halten
  }
  gpio_sleep_sel_dis((gpio_num_t)TFT_RST);     // Display darf nicht resetten
  gpio_sleep_sel_dis((gpio_num_t)TFT_CS);
  letzteAktivitaet = millis();
}

static void Schlafen()
{
  // Display und Funk aus
  if (TFT_BL >= 0) digitalWrite(TFT_BL, LOW);
  tft.enableSleep(true);
  espNowConnected = false;
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);

  // Jeder Taster weckt (LOW = gedrückt)
  for (int pin : WECK_PINS)
    gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();

  esp_light_sleep_start();   // hier steht das Programm bis zum Tastendruck

  for (int pin : WECK_PINS)
    gpio_wakeup_disable((gpio_num_t)pin);

  // Alles wieder an
  tft.enableSleep(false);
  delay(120);                // das Display braucht nach dem Aufwachen kurz
  if (TFT_BL >= 0) digitalWrite(TFT_BL, HIGH);
  SetupESP_NOW();

  // Der Weck-Druck soll nichts schalten: erst auf Loslassen warten
  while (TasterGedrueckt()) delay(10);
  delay(50);
}

void SchlafenPruefen()
{
  bool aktiv = TasterGedrueckt()
            || geschwAktuell != 0                  // Poti nicht in Mitte
            || geschwLok1 != 0 || geschwLok2 != 0  // eine Lok fährt noch
            || auswahlHauptAnzeige != -1           // Encoder wird benutzt
            || imAuswahlMenue;

  if (aktiv)
  {
    letzteAktivitaet = millis();
    return;
  }

  if (millis() - letzteAktivitaet >= RESET_TIMEOUT * 1000UL)
  {
    Schlafen();
    letzteAktivitaet = millis();
  }
}