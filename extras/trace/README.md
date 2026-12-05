# Signalvergleich Arduino ↔ ESPHome

Prüft auf dem Rechner, ohne Panel, ob die ESPHome-Komponente ([components/ses_epaper/](../../components/ses_epaper/)) dieselben Signale an das Panel schickt wie der Arduino-Treiber ([src/](../../src/)).

Beide laufen gegen ein nachgebildetes Panel ([sim.cpp](sim.cpp)). Es liest die Bytes direkt von den Pins: bei Bit-Bang von CLK/DIN, beim Arduino-Treiber aus dem Hardware-SPI. Es zeichnet jeden CS-Rahmen (Befehl, Daten, DC) und jeden Wechsel an RST mit Zeit auf und beantwortet die Lesebefehle `0x70` (Chip-ID) und `0xB9` (OTP). Nach dem Refresh-Befehl `0x15` hält es BUSY so lange LOW wie ein echter Refresh dauert. Beide Treiber zeichnen dasselbe Muster aus Rahmen, Diagonale, rotem Rechteck und Rauschen.

ESPHome ruft `loop()` dabei wie auf dem Gerät nur in festen Abständen auf (Standard 16 ms). So zeigen sich auch Wartezeiten, die auf diesen Takt gedehnt werden.

Außerdem prüft der Vergleich für jedes Panel eine falsche Chip-ID: `begin()` muss `false` liefern, die ESPHome-Komponente muss gesperrt sein, und beim Bildaufbau darf kein einziges Byte an das Panel gehen. Mit `skipIdCheck()` bzw. `skip_id_check` muss der Bildaufbau trotzdem laufen.

## Aufruf

Braucht nur einen C++20-Compiler (clang oder gcc) und `make`.

```
cd extras/trace
make              # bauen und vergleichen, loop() alle 16 ms
make run GAP=1    # loop() jede Millisekunde
make dump         # zusätzlich alle Ereignisse beider Treiber ausgeben
```

## Ausgabe

```
=== 7,4" Bildaufbau: Arduino 251 / ESPHome 251 Ereignisse
Inhalt: IDENTISCH (alle Befehle, Daten, CRC der Bildebenen, RST)
  Pause vor   1 RST 1        Arduino   200.000 ms  ESPHome   208.000 ms  (+8.000)
  ...
Pausen: 3 von 250 weichen um mehr als 1.5 ms ab, groesste Abweichung 28.000 ms
```

- **Inhalt** vergleicht Befehle, Parameter, Bildebenen (Länge und CRC) und RST exakt. Bei einer Abweichung stehen die Ereignisse um die erste Abweichung daneben. Der Rückgabewert ist dann 1.
- **Pausen** vergleicht die Zeit zwischen zwei Ereignissen. Abweichungen über 1,5 ms werden aufgelistet. Sie ändern den Rückgabewert nicht, müssen aber begründet sein.

Stand 2026-12: Der Inhalt ist für das 5,65", das 7,4", das 4,2" und beide Varianten des 5,81" identisch. Beim 5,81" werden zusätzlich die Lesezugriffe beim Start (OTP, Chip-ID) verglichen, mit den echten OTP-Inhalten beider Varianten; auch sie sind identisch. Außerdem prüft der Vergleich einen Neustart (`on_shutdown()`) mitten im Refresh: Die Signale müssen dann trotzdem dem vollständigen Ablauf entsprechen. Ein Neustart, während noch Bilddaten gesendet werden, darf die Hochspannung nicht einschalten (kein Befehl `05`). Beim 4,2" sind unter ESPHome einige Pausen vor dem Einschalten (Reset, Soft-Reset, zwischen den Ebenen) und vor dem Ausschalten bis 22 ms länger. Beim 5,65", 7,4" und 5,81" sind drei Pausen länger: die Wartezeit beim Reset (+8 ms, +25 ms) und das Erkennen des Refresh-Endes (+28 ms). Keine davon liegt in einem Abschnitt, in dem die Hochspannung hochfährt oder abschaltet.

## Hintergrund

Beim ersten ESPHome-Test am 7,4" fiel das Panel aus. Der Vergleich zeigte identische Bytes, aber gedehnte Wartezeiten: Die Hochspannungsrampen (2 ms je Stufe) liefen im `loop()`-Takt mit etwa 16 ms je Stufe. Seitdem laufen Ein- und Ausschalten in einem kritischen Abschnitt am Stück (`op_critical_()` in [ses_epaper.h](../../components/ses_epaper/ses_epaper.h)). Ob die Dehnung den Ausfall verursacht hat, ist nicht geklärt. Das ausgefallene Panel meldet weiter seine Chip-ID, zeigt aber auch mit dem Arduino-Treiber kein Bild mehr. Ein zweites 7,4" läuft mit dem korrigierten Ablauf (Refresh 27,7 s).

## Neues Panel aufnehmen

1. In [arduino_side.cpp](arduino_side.cpp) und [esphome_side.cpp](esphome_side.cpp) je eine Funktion nach dem Vorbild von `arduino_74()` und `esphome_74()` anlegen, in [common.h](common.h) deklarieren.
2. Im `Makefile` die Arduino-Quelle unter `ARDUINO_SRC` ergänzen. ESPHome-Quellen werden automatisch gefunden.
3. In [main.cpp](main.cpp) beide aufrufen und mit `compare()` vergleichen.

Die Nachbildungen der Arduino- und ESPHome-Header in `mock_arduino/` und `mock_esphome/` enthalten nur das, was die Treiber benutzen.
