/*
  IniK-Box - Messwerte, 3-Seiten-Menue und Web-Steuerung
  Informatik im Kontext, WiSe 26/27 - Uebungszettel 07 (Aufgabe 1d & 2a)
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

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

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();

  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;

  druck = bmp.readPressure() / 100.0F;
}

// ---------- Ausgabe 1: Display (3 Seiten) ----------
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
  } else {
    display.print("Druck:");
    display.setCursor(0, 25);
    display.print(druck, 1);
    display.print(" hPa");
  }

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<meta http-equiv='refresh' content='10'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Aktive Seite: " + String(menuIndex + 1) + " / 3</p>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";
  seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Start</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void handleWeiter() {
  menuIndex = (menuIndex + 1) % 3;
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
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x76)) Serial.println("BMP280 meldet sich nicht (0x76)");

  // ---------- ins WLAN ----------
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);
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
    menuIndex = (menuIndex + 1) % 3;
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