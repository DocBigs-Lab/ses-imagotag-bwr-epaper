// Demo: Epd74-Treiber mit Adafruit GFX auf dem SES-imagotag 7,4" BWR.
// Das Bild wird einmal beim Start gezeichnet; Reset-Taste (EN) zeichnet neu.
// Board: Waveshare e-Paper ESP32 Driver Board (Schalter 1 = B, 2 = ON) oder,
// mit -DBOARD_SEENGREAT_C6, Seengreat ESP32-C6 E-Paper Driver Board (S1 = ON, S2 = ON).
#include <Arduino.h>

#include <Epd74.h>
#include <SesDemo.h>

#if defined(BOARD_SEENGREAT_C6)
static Epd74 epd(epdPinsSeengreatC6());
#else
static Epd74 epd;
#endif

// Demobild aus der Bibliothek (src/demo/SesDemo74.cpp)
static void drawDemo() { SesEpaper::drawDemo74(epd); }

static void show(const char *what) {
    Serial.printf("%s ... ", what);
    bool ok = epd.display();
    Serial.printf("%s, %lu ms\n", ok ? "ok" : "BUSY-Timeout", (unsigned long)epd.lastRefreshMs());
}

// Gegen Geisterbilder: mehrmals schwarz, rot, weiss (je ca. 28 s)
static void cleanPanel(int rounds) {
    for (int r = 1; r <= rounds; r++) {
        Serial.printf("Reinigung Runde %d/%d\n", r, rounds);
        epd.fillScreen(EPD_BLACK); show("  schwarz");
        epd.fillScreen(EPD_RED);   show("  rot");
        epd.fillScreen(EPD_WHITE); show("  weiss");
    }
}

static bool g_bereit = false;   // begin() ok: Panel erkannt

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== Epd74 Demo ===");

    // epd.skipIdCheck();   // Notausgang fuer unbekannte Varianten, auf eigenes Risiko
    bool ok = epd.begin();
    Serial.printf("Chip-ID: %06lX (erwartet 71325A)\n", (unsigned long)epd.chipId());
    if (!ok) {
        Serial.println(epd.idOk() ? "Kein Speicher fuer die Bildpuffer."
                                  : "Panel passt nicht zu Epd74: kein Bildaufbau, Hochspannung bleibt aus.");
        return;
    }
    g_bereit = true;

    epd.setTemperature(25);
    drawDemo();
    Serial.println("Sende Bild, Refresh dauert ca. 28 s ...");
    ok = epd.display();
    Serial.printf("%s, Refresh %lu ms\n", ok ? "Fertig" : "BUSY-Timeout", (unsigned long)epd.lastRefreshMs());
    Serial.println("Befehle: c = Panel reinigen (2 Runden), d = Demo neu zeichnen");
}

void loop() {
    if (!g_bereit || !Serial.available()) return;
    switch (Serial.read()) {
        case 'c': cleanPanel(2); Serial.println("Reinigung fertig."); break;
        case 'd': drawDemo(); show("Demo"); break;
        default: break;
    }
}
