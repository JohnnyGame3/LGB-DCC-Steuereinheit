#include "defines.h"
#include "ESPNowSenden.h"
#include "Liste.h"
#include <Preferences.h>

static const int MAX_EINTRAEGE = 80;
static const int SPALTEN = MAX_SPALTEN_LOK / 2;       // Name + 15 Funktionen
static const int FUNKTIONEN = 13;                     // mehr zeigt das Zusatz-Menü nicht an
static const int LOK_ZEILEN = 24;                     // Leerzeile + Loks der Zentrale
static const int WEICHEN = 44;
static const int TEXT = 11+1;                         // höchstens 11 Zeichen je Name (+ Endezeichen)
static const uint32_t ABFRAGE_MS = 10000;             // so oft wird nach Änderungen gefragt
static const char *LEER = "/";

int lokZeilenAnzahl = 0;
int weichenAnzahl = 0;
const char *lokCharArray[MAX_ZEILEN][MAX_SPALTEN_LOK / 2];
int intArray[MAX_ZEILEN][MAX_SPALTEN_LOK / 2];
const char *weicheCharArray[MAX_SPALTEN_WEICHEN];
int weicheIntArray[MAX_SPALTEN_WEICHEN];

// feste Speicherplätze für die Namen: Sie werden bei einer neuen Liste nur überschrieben
static char lokText[LOK_ZEILEN][SPALTEN][TEXT];
static char weichenText[WEICHEN][TEXT];

struct Eintrag { char typ; char text[246]; };
static Eintrag eintraege[MAX_EINTRAEGE];
static volatile int anzahl = -1;                      // laut Zentrale, -1 = noch nichts empfangen
static volatile bool da[MAX_EINTRAEGE];
static volatile bool wartet = false;                  // nur dann werden Pakete angenommen
static volatile bool neueListe = false;
static uint32_t stand = 0;                            // Prüfsumme der aktiven Liste
static uint32_t gefragt = 0;

void ListeEmpfang(const uint8_t *m, int len)
{
  if (!wartet || len < 5 || len > 250 || m[0] != 0xDC || m[1] != 0xC4) return;
  if (m[4] == 'U') { wartet = false; return; }        // nichts geändert
  int n = m[2], i = m[3];
  if (n < 1 || n > MAX_EINTRAEGE || i >= n) return;
  eintraege[i].typ = m[4];
  memcpy(eintraege[i].text, m + 5, len - 5);
  eintraege[i].text[len - 5] = 0;
  da[i] = true;
  anzahl = n;
  for (int k = 0; k < n; k++)
    if (!da[k]) return;
  wartet = false;                                     // vollständig
  neueListe = true;
}

static void Anfragen()
{
  wartet = false;
  anzahl = -1;
  for (int i = 0; i < MAX_EINTRAEGE; i++) da[i] = false;
  wartet = true;
  gefragt = millis();
  ListeAnfordern(stand);
}

// Die Display-Schrift kennt keine UTF-8-Umlaute
static const char *Name(const char *s, char *ziel)
{
  String t = s;
  t.replace("ä", "ae"); t.replace("ö", "oe"); t.replace("ü", "ue");
  t.replace("Ä", "Ae"); t.replace("Ö", "Oe"); t.replace("Ü", "Ue"); t.replace("ß", "ss");
  strlcpy(ziel, t.c_str(), TEXT);
  return ziel;
}

// nächstes Feld bis ';', nullptr = Ende
static char *Feld(char **rest)
{
  char *a = *rest;
  if (!a) return nullptr;
  char *e = strchr(a, ';');
  if (e) { *e = 0; *rest = e + 1; }
  else *rest = nullptr;
  return a;
}

static void LeereLok(int z)
{
  for (int s = 0; s < SPALTEN; s++) { lokCharArray[z][s] = LEER; intArray[z][s] = -1; }
  intArray[z][0] = 0;                                 // Adresse 0 ignoriert die Zentrale
}

// Füllt die Arrays aus den Einträgen. Zeile 0 bleibt leer.
static void Uebernehmen(int n)
{
  int z = 0, w = 0;
  LeereLok(0);
  weicheCharArray[0] = LEER;
  weicheIntArray[0] = 0;
  for (int i = 0; i < n; i++)
  {
    char text[246];
    strlcpy(text, eintraege[i].text, sizeof(text));
    char *rest = text;
    char *name = Feld(&rest), *adr = Feld(&rest);
    if (!name || !adr) continue;
    if (eintraege[i].typ == 'L' && z + 1 < LOK_ZEILEN)
    {
      LeereLok(++z);
      lokCharArray[z][0] = Name(name, lokText[z][0]);
      intArray[z][0] = atoi(adr);
      for (int s = 1; s <= FUNKTIONEN; s++)
      {
        char *fn = Feld(&rest), *nr = Feld(&rest);
        if (!fn || !nr) break;
        lokCharArray[z][s] = Name(fn, lokText[z][s]);
        intArray[z][s] = atoi(nr);
      }
    }
    else if (eintraege[i].typ == 'W' && w + 2 < WEICHEN)
    {
      ++w;
      weicheCharArray[w] = Name(name, weichenText[w]);
      weicheIntArray[w] = atoi(adr);
    }
  }
  while (z < 2) LeereLok(++z);                        // das Display braucht mindestens drei Zeilen
  while (w < 2) { weicheCharArray[++w] = LEER; weicheIntArray[w] = 0; }
  weicheCharArray[w + 1] = nullptr;                   // Ende-Markierung für Array1DLaenge()
  lokZeilenAnzahl = z;
  weichenAnzahl = w;
}

// Gespeicherter Text: je Zeile <Typ><Felder>, genau wie in der Zentrale
static String AlsText(int n)
{
  String t;
  for (int i = 0; i < n; i++) { t += eintraege[i].typ; t += eintraege[i].text; t += '\n'; }
  return t;
}

static uint32_t Pruefsumme(const String &s)
{
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < s.length(); i++) h = (h ^ (uint8_t)s[i]) * 16777619u;
  return h;
}

static void Speichern(const String &t)
{
  Preferences p;
  p.begin("liste", false);
  p.putBytes("daten", t.c_str(), t.length());
  p.end();
}

static void AusNVS()
{
  Preferences p;
  p.begin("liste", false);
  size_t len = p.getBytesLength("daten");
  char *puffer = len ? (char *)malloc(len + 1) : nullptr;
  if (puffer) p.getBytes("daten", puffer, len);
  p.end();

  int n = 0;
  if (puffer)
  {
    puffer[len] = 0;
    char *zeile = puffer;
    while (*zeile && n < MAX_EINTRAEGE)
    {
      char *ende = strchr(zeile, '\n');
      if (ende) *ende = 0;
      eintraege[n].typ = zeile[0];
      strlcpy(eintraege[n].text, zeile + 1, sizeof(eintraege[n].text));
      n++;
      if (!ende) break;
      zeile = ende + 1;
    }
    free(puffer);
  }
  if (n) stand = Pruefsumme(AlsText(n));
  Uebernehmen(n);                                     // ohne gespeicherte Liste: nur Leereinträge
}

static int Suche(int adr, int ersatz, bool lok)
{
  int ende = lok ? lokZeilenAnzahl : weichenAnzahl;
  for (int i = 1; i <= ende; i++)
    if (adr > 0 && (lok ? intArray[i][0] : weicheIntArray[i]) == adr) return i;
  return ersatz;
}

bool ListeBereit()
{
  return neueListe && !imAuswahlMenue && !geschwLok1Aktiv && !geschwLok2Aktiv;
}

void ListeAnwenden()
{
  if (!ListeBereit()) return;
  int a1 = intArray[l1][0], a2 = intArray[l2][0];
  int b1 = weicheIntArray[w1], b2 = weicheIntArray[w2];

  int n = anzahl;
  String text = AlsText(n);
  Uebernehmen(n);
  Speichern(text);
  stand = Pruefsumme(text);

  // Auswahl behalten (nach Adresse), sonst auf den ersten bzw. zweiten Eintrag
  l1 = Suche(a1, 1, true);
  l2 = Suche(a2, 2, true);
  w1 = Suche(b1, 1, false);
  w2 = Suche(b2, 2, false);
  if (intArray[l1][0] != a1) l1F1s = l1F2s = l1Zs = false;
  if (intArray[l2][0] != a2) l2F1s = l2F2s = l2Zs = false;
  if (weicheIntArray[w1] != b1) w1s = false;
  if (weicheIntArray[w2] != b2) w2s = false;
  neueListe = false;
}

void ListeTick()
{
  if (!neueListe && millis() - gefragt >= ABFRAGE_MS) Anfragen();
}

void ListeLaden()
{
  AusNVS();
  for (int versuch = 0; versuch < 2 && !neueListe; versuch++)
  {
    Anfragen();
    uint32_t start = millis();
    while (wartet && millis() - start < 800) delay(10);
    if (!wartet) break;                               // Antwort erhalten
  }
  ListeAnwenden();
}

int Array1DLaenge(const char *Array[])
{
  int n = 0;
  while (Array[n] != nullptr) ++n;
  return n - 1;
}
