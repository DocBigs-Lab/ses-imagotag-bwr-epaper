// Demo: Epd581-Treiber mit Adafruit GFX auf dem SES-imagotag VUSION 5.9 BWR (5,81", E2581JS061).
// Das Bild wird einmal beim Start gezeichnet; Reset-Taste (EN) zeichnet neu.
// Board: Waveshare e-Paper ESP32 Driver Board (Schalter 1 = B, 2 = ON) oder,
// mit -DBOARD_SEENGREAT_C6, Seengreat ESP32-C6 E-Paper Driver Board (S1 = ON, S2 = ON).
// "OL" und "UR" markieren die Ecken oben links und unten rechts (Flexkabel rechts).
#include <Arduino.h>

#include <Epd581.h>
#include <SesDemo.h>

#if defined(BOARD_SEENGREAT_C6)
static Epd581 epd(epdPinsSeengreatC6());
#else
static Epd581 epd;
#endif

// Demobild aus der Bibliothek (src/demo/SesDemo581.cpp)
static void drawDemo() { SesEpaper::drawDemo581(epd); }

static void show(const char *what) {
    Serial.printf("%s ... ", what);
    bool ok = epd.display();
    Serial.printf("%s, %lu ms\n", ok ? "ok" : "BUSY-Timeout", (unsigned long)epd.lastRefreshMs());
}

static void cleanPanel(int rounds) {
    for (int r = 1; r <= rounds; r++) {
        Serial.printf("Reinigung Runde %d/%d\n", r, rounds);
        epd.fillScreen(EPD_BLACK); show("  schwarz");
        epd.fillScreen(EPD_RED);   show("  rot");
        epd.fillScreen(EPD_WHITE); show("  weiss");
    }
}

static void printHelp() {
    Serial.println("Befehle: c = Panel reinigen (2 Runden), d = Demo neu zeichnen, o = OTP ausgeben");
}

static void dumpOtp() {
    const uint8_t *o = epd.otp();
    Serial.println("OTP (128 Byte):");
    for (int i = 0; i < 128; i++) {
        if (i % 16 == 0) Serial.printf("  %02X:", i);
        Serial.printf(" %02X", o[i]);
        if (i % 16 == 15) Serial.println();
    }
    const uint8_t *u = &o[0x15];
    Serial.printf("DUW: Byte %u..%u, Zeile %u..%u\n", u[0], u[1],
                  u[2] | (u[3] << 8), u[4] | (u[5] << 8));
}

static bool g_bereit = false;   // begin() ok: Panel erkannt

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== Epd581 Demo ===");

    // epd.skipIdCheck();   // Notausgang fuer unbekannte Varianten, auf eigenes Risiko
    bool ok = epd.begin();
    Serial.printf("Chip-ID: %06lX (erwartet 168705 bei Generation 06, 71385A bei 0G)\n", (unsigned long)epd.chipId());
    dumpOtp();
    if (!ok) {
        if (!epd.otpValid())
            Serial.println("OTP passt nicht (Kennung 0x16 oder 0x17, 32 Byte x 720 Zeilen erwartet) oder kein Speicher.");
        else
            Serial.println("Chip-ID passt nicht zur Generation im OTP.");
        Serial.println("Kein Bildaufbau, Hochspannung bleibt aus. Bitte die Ausgabe oben schicken.");
        return;
    }
    g_bereit = true;
    Serial.printf("Generation: %s\n", epd.isGen06() ? "06 (E2581JS061)" : "0G (E2581JS0G1)");

    epd.setTemperature(25);
    drawDemo();
    Serial.println("Sende Bild ...");
    show("Demo");
    printHelp();
}

void loop() {
    if (!g_bereit || !Serial.available()) return;
    switch (Serial.read()) {
        case 'c': cleanPanel(2); Serial.println("Reinigung fertig."); break;
        case 'd': drawDemo(); show("Demo"); break;
        case 'o': dumpOtp(); break;
        case 'h': printHelp(); break;
        default: break;
    }
}
