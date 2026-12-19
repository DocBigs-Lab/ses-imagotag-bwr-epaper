// Demo: Epd42-Treiber mit Adafruit GFX auf dem SES-imagotag 4,2" BWR
// (Pervasive E2417JS0D1). Das Bild wird einmal beim Start gezeichnet.
// Board: Waveshare e-Paper ESP32 Driver Board (Schalter 1 = B, 2 = ON) oder,
// mit -DBOARD_SEENGREAT_C6, Seengreat ESP32-C6 E-Paper Driver Board (S1 = ON, S2 = ON).
#include <Arduino.h>

#include <Epd42.h>
#include <SesDemo.h>

#if defined(BOARD_SEENGREAT_C6)
static Epd42 epd(epdPinsSeengreatC6());
#else
static Epd42 epd;
#endif

static float g_temp = 25;   // Grad C, mit 't' umschaltbar

// Demobild aus der Bibliothek (src/demo/SesDemo42.cpp)
static void drawDemo() { SesEpaper::drawDemo42(epd); }

static void show(const char *what) {
    Serial.printf("%s bei %.0f C ... ", what, g_temp);
    bool ok = epd.display();
    Serial.printf("%s, %lu ms\n", ok ? "ok" : "BUSY-Timeout", (unsigned long)epd.lastRefreshMs());
}

// Gegen Geisterbilder: mehrmals schwarz, rot, weiss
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
    Serial.println("\n=== Epd42 Demo ===");

    // epd.skipIdCheck();   // Notausgang fuer unbekannte Varianten, auf eigenes Risiko
    bool ok = epd.begin();
    Serial.printf("Antwort auf 0x70: %06lX (erwartet 0007FF)\n", (unsigned long)epd.chipId());
    if (!ok) {
        Serial.println(epd.idOk() ? "Kein Speicher fuer die Bildpuffer."
                                  : "Panel passt nicht zu Epd42: kein Bildaufbau, Hochspannung bleibt aus.");
        return;
    }
    g_bereit = true;

    epd.setTemperature(g_temp);
    drawDemo();
    show("Demo");
    Serial.println("Befehle: c = reinigen (2 Runden), d = Demo neu zeichnen,");
    Serial.println("         t = Temperatur umschalten (25, 15, 5 C) und neu zeichnen");
}

void loop() {
    if (!g_bereit || !Serial.available()) return;
    switch (Serial.read()) {
        case 'c': cleanPanel(2); Serial.println("Reinigung fertig."); break;
        case 'd': drawDemo(); show("Demo"); break;
        case 't':
            g_temp = g_temp > 20 ? 15 : g_temp > 10 ? 5 : 25;
            epd.setTemperature(g_temp);
            drawDemo();
            show("Demo");
            break;
        default: break;
    }
}
