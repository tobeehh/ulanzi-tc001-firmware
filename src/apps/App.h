#pragma once
#include <Arduino.h>
#include "../hal/Buttons.h"

// Eine App ist genau ein Bildschirm auf 32x8 Pixeln.
//
// Die Trennung, die im e-Ink-Projekt schon trug, bleibt: fetch() holt Daten
// und laeuft im Datentask (darf Sekunden dauern), draw() malt nur aus dem,
// was im Speicher liegt, und laeuft ~50x/s im Renderloop. Alles, was beide
// anfassen, wird unter AppManager::Lock kopiert.
class App {
public:
    virtual ~App() {}

    virtual const char* name() const = 0;
    virtual uint32_t    refreshIntervalMs() const = 0;

    // Im Datentask. true = neue Daten liegen vor.
    virtual bool fetch() = 0;

    // Im Renderloop. `now` ist millis(), Animationen haengen an der Uhr.
    virtual void draw(uint32_t now) = 0;

    // Rotation ueberspringt die App, solange sie nichts zu sagen hat.
    virtual bool ready() const = 0;

    // Farbe, in der die Tastenrueckmeldung ueber dieser App laeuft.
    virtual uint32_t accent() const { return 0xFFFFFF; }

    // Was die App gerade zeigt, in Worten - fuer die Weboberflaeche. Auf 32x8
    // ist nicht zu erkennen, ob da eine 4 oder eine 14 steht, und schon gar
    // nicht, welche Linie wohin faehrt.
    virtual String status() const { return String(); }

    virtual void onButton(Buttons::Id, bool long_press) { (void)long_press; }
    virtual void onShow() {}
};
