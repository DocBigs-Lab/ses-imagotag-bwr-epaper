// Demo: Epd266Y-Treiber mit Adafruit GFX auf dem SES-imagotag 2,66" BWRY
// (Pervasive E2266QS0F9, Schwarz/Weiss/Rot/Gelb), experimentell. Das Bild wird
// einmal beim Start gezeichnet; Reset-Taste (EN) zeichnet neu. Flexkabel rechts.
// Board: Waveshare e-Paper ESP32 Driver Board (Schalter 1 = B, 2 = ON) oder,
// mit -DBOARD_SEENGREAT_C6, Seengreat ESP32-C6 E-Paper Driver Board (S1 = ON, S2 = ON).
#include <Arduino.h>

#include <Epd266Y.h>
#include <SesDemo.h>

#if defined(BOARD_SEENGREAT_C6)
static Epd266Y epd(epdPinsSeengreatC6());
#else
static Epd266Y epd;
#endif

// Demobild aus der Bibliothek (src/demo/SesDemo266Y.cpp)
static void drawDemo() { SesEpaper::drawDemo266Y(epd); }

static void show(const char *what) {
    Serial.printf("%s ... ", what);
    bool ok = epd.display();
    Serial.printf("%s, %lu ms\n", ok ? "ok" : "BUSY-Timeout", (unsigned long)epd.lastRefreshMs());
}

// Gegen Geisterbilder: mehrmals schwarz, rot, gelb, weiss (je ca. 23 s)
static void cleanPanel(int rounds) {
    for (int r = 1; r <= rounds; r++) {
        Serial.printf("Reinigung Runde %d/%d\n", r, rounds);
        epd.fillScreen(EPD_BLACK);  show("  schwarz");
        epd.fillScreen(EPD_RED);    show("  rot");
        epd.fillScreen(EPD_YELLOW); show("  gelb");
        epd.fillScreen(EPD_WHITE);  show("  weiss");
    }
}

static bool g_bereit = false;   // begin() ok: Panel erkannt, OTP gelesen

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== Epd266Y Demo ===");

    bool ok = epd.begin();
    Serial.printf("Chip-ID: %06lX (erwartet 830201), OTP %s\n", (unsigned long)epd.chipId(),
                  epd.otpOk() ? "ok" : "nicht gelesen oder unpassend");
    if (!ok) {
        if (epd.chipId() == Epd266Y::CHIP_ID && !epd.otpOk())
            Serial.println("OTP passt nicht (Pruefbyte A5 oder 152 x 296 fehlt): kein Bildaufbau, Hochspannung bleibt aus.");
        else if (epd.chipId() == Epd266Y::CHIP_ID)
            Serial.println("Kein Speicher fuer den Bildpuffer (11 248 Byte).");
        else
            Serial.println("Panel passt nicht zu Epd266Y: kein Bildaufbau, Hochspannung bleibt aus.");
        return;
    }
    g_bereit = true;

    epd.setTemperature(25);
    drawDemo();
    Serial.println("Sende Bild, Refresh dauert ca. 23 s ...");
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
