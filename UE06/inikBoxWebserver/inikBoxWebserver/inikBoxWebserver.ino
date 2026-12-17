#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte
float druck      = 0;        // Hektopascal

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck zur ersten Seite

int menuIndex    = 0;
int letzterIndex = -1;
const int ANZAHL_MENUSEITEN = 4; // 0: Temp, 1: Feuchte, 2: Druck, 3: Nachricht

String empfangeneNachricht = "";

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();

  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;

  druck = bmp.readPressure() / 100.0F;
}

// Hilfsfunktion: Nachricht auf Display ausgeben (~10 Zeichen pro Zeile bei 6x10 auf 64 px Breite)
void zeichneNachrichtAufDisplay(const String& msg) {
  display.setFont(u8g2_font_6x10_tf);
  int y = 21;
  const int maxZeichenProZeile = 10;

  if (msg.length() == 0) {
    display.setCursor(0, y);
    display.print("(keine)");
    return;
  }

  for (unsigned int i = 0; i < msg.length(); i += maxZeichenProZeile) {
    if (y > 38) break; // Platz lassen für IP/Status unten bei y = 46
    String zeile = msg.substring(i, min((unsigned int)msg.length(), i + maxZeichenProZeile));
    display.setCursor(0, y);
    display.print(zeile);
    y += 10;
  }
}

// ---------- Ausgabe 1: Display (4 Seiten) ----------
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 12);

  if (menuIndex == 0) {
    display.print("Temp:");
    display.setCursor(0, 25);
    display.print(temperatur, 1);
    display.print(" C");
  } else if (menuIndex == 1) {
    display.print("Feuchte:");
    display.setCursor(0, 25);
    display.print(feuchte, 1);
    display.print(" %");
  } else if (menuIndex == 2) {
    display.print("Druck:");
    display.setCursor(0, 25);
    display.print(druck, 1);
    display.print(" hPa");
  } else {
    display.print("Nachricht:");
    zeichneNachrichtAufDisplay(empfangeneNachricht);
  }

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite Startseite ----------
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Aktive Seite: " + String(menuIndex + 1) + " / " + String(ANZAHL_MENUSEITEN) + "</p>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";

  seite += "<form action='/nachricht' method='post'>";
  seite += "<input type='text' name='text' maxlength='40' placeholder='Nachricht...'>";
  seite += "<button type='submit'>Senden</button>";
  seite += "</form>";

  if (empfangeneNachricht.length() > 0) {
    seite += "<p>Aktuelle Nachricht: " + empfangeneNachricht + "</p>";
  }

  seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Start</a> | <a href='/ueber'>&Uuml;ber diese Box</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

// ---------- Ausgabe 3: Seite /ueber ----------
void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>&Uuml;ber diese Box</title></head><body>";

  seite += R"(<h1>&Uuml;ber diese Box</h1>
  <h2>Steckbrief</h2>
  <p>Eine unzureichende Regulierung der Temperatur und Luftfeuchtigkeit im Gew&auml;chshaus kann das Wachstum von Obst und Gem&uuml;se beeintr&auml;chtigen. Die Box hilft G&auml;rtnern und Menschen, die im eigenen Garten Obst und Gem&uuml;se anbauen, dabei, die Umgebungsbedingungen zu kontrollieren. Au&szlig;erdem benachrichtigt sie bei kritischen Messwerten, beispielsweise wenn die Luftfeuchtigkeit zu hoch ist und das Fenster ge&ouml;ffnet werden muss. Im Vergleich zu einer Wetterstation aus dem Kaufhaus ist sie kosteng&uuml;nstiger und kann ganz nach pers&ouml;nlichen Bed&uuml;rfnissen programmiert werden.</p>
  <h2>Ziele</h2>
  <ul>
    <li>Temperatur, Luftfeuchtigkeit und Luftdruck messen und anzeigen (mit vorhandener Hardware: C3-Mini, AHT20, BMP280)</li>
    <li>Warnen, wenn Messwerte zu hoch oder zu niedrig sind (mit zus&auml;tzlichem Code bzw. RGB-LED/Buzzer)</li>
    <li>Aufzeichnung und Anzeige des Verlaufs der Messwerte (mit zus&auml;tzlichem Code)</li>
  </ul>
  <p><a href='/'>Zur&uuml;ck zur Startseite</a></p>)";

  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void nimmNachricht() {
  if (server.hasArg("text")) {
    empfangeneNachricht = server.arg("text");
    menuIndex = 3; // auf Nachrichtenseite springen
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleWeiter() {
  menuIndex = (menuIndex + 1) % ANZAHL_MENUSEITEN;
  zeigeAufDisplay();
  sendeSeite();
}

void handleStart() {
  menuIndex = 0;
  zeigeAufDisplay();
  sendeSeite();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);

  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.begin();
  display.enableUTF8Print(); // für Umlaute auf dem Display

  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Starte WLAN");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  // ---------- eigenes WLAN (Access Point) starten ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAP("IniK-Box-Buesra", "weihnachtsbox2026"); // Passwort mit mind. 8 Zeichen
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("AP-SSID: IniK-Box-Buesra | IP: http://");
  Serial.println(WiFi.softAPIP());

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);
  server.on("/ueber", sendeUeber);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/weiter", handleWeiter);
  server.on("/start", handleStart);
  server.begin();

  messen();
  zeigeAufDisplay();
  letzterIndex = menuIndex;
}

void loop() {
  server.handleClient();

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % ANZAHL_MENUSEITEN;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }

  if (menuIndex != letzterIndex) {
    zeigeAufDisplay();
    letzterIndex = menuIndex;
  }

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay();
  }
}
