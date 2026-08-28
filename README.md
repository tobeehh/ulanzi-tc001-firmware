# Ulanzi TC001 — eigene Firmware

Eine eigenständige ESP32-Firmware für die **Ulanzi TC001** (32×8 RGB-Pixeluhr),
als Alternative zu AWTRIX. Acht Apps, die ihre Daten selbst holen, eine
Weboberfläche mit Live-Vorschau des Panels, und drei Tasten, die wirklich der
Firmware gehören.

> **English TL;DR** — Standalone ESP32 firmware for the Ulanzi TC001 pixel
> clock, an alternative to AWTRIX. Eight self-contained apps (clock, e-bike
> battery, weather, Hamburg public transport, waste collection, fuel prices,
> Elbe water level, pollen count), a web UI with a live panel preview, and full
> control over the three buttons. Code comments and docs are in German; several
> apps are Hamburg-specific.

![Die acht Apps](docs/images/apps.svg)

*Alle Bilder oben sind echte Framebuffer-Aufnahmen vom Gerät, über
`GET /api/screen` ausgelesen. Über jedem Panel ist der Tastenstreifen der
TC001 eingezeichnet.*

---

## Was sie kann

| App | Quelle | Mitteltaste blättert |
|---|---|---|
| `clock` | NTP | Uhrzeit → Datum → Wochentag |
| `cowboy` | Cowboy-API (E-Bike) | Ladung → Reichweite → Gesamtkilometer |
| `weather` | Open-Meteo | jetzt → heute → morgen |
| `hvv` | HVV GTI | nächste Abfahrt · **lang:** nächste Haltestelle |
| `muell` | Stadtreinigung Hamburg | nächster Abfuhrtermin |
| `sprit` | Tankerkönig | nächste Tankstelle |
| `pegel` | Pegelonline (WSV) | nächste Messstelle |
| `pollen` | DWD | nächste Pollenart |

Jede App lässt sich einzeln abschalten. Eine abgeschaltete App wird
übersprungen **und** fragt keine Daten mehr ab — sonst liefen im Hintergrund
weiter Anmeldungen gegen fremde Dienste.

`clock` braucht nichts weiter als WLAN. `weather`, `pegel`, `pollen` und
`muell` brauchen keinen Schlüssel, nur Koordinaten bzw. eine Kennung.
`cowboy`, `hvv` und `sprit` brauchen Zugangsdaten (siehe unten).

## Tasten

|  | kurz | lang |
|---|---|---|
| **links** | vorige App | — |
| **Mitte** | App-eigene Funktion | Rotation anhalten / weiterlaufen |
| **rechts** | nächste App | — |

Jeder Druck quittiert **an der Spalte der gedrückten Taste**: eine Ringwelle
läuft von dort aus, bei der Mitteltaste zusätzlich ein Vorhang. Beim Appwechsel
fährt das neue Bild aus der Richtung herein, in die die Taste zeigt.

Die Tasten sitzen auf den Panelspalten **11 / 16 / 20**. Diese Werte sind am
Gerät eingemessen, nicht geschätzt — wie, steht in [`extras/`](extras/).

## Weboberfläche

`http://ulanzi.local` (oder die IP). Die Seite liegt als Literal im Flash,
`pio run -t uploadfs` ist dafür nicht nötig.

![Weboberfläche](docs/images/webui.jpg)

Live-Vorschau des Panels, drei Bedientasten an den echten Spaltenpositionen —
die durch dieselbe Behandlung laufen wie die Hardwaretasten, inklusive
Animation —, anklickbare App-Chips, und Kacheln für Akku, Helligkeit,
Lichtsensor, Temperatur, Luftfeuchte, WLAN, Speicher und Laufzeit.

![Apps ein- und ausschalten](docs/images/webui-apps.jpg)

Einstellbar: Helligkeitskurve (Maximum, Minimum im Dunkeln, Gamma,
Sensorskala), Rotationsdauer, Abgleich der Messfühler, HVV-Haltestellenliste
und alle Zugangsdaten.

## Hardware

ESP32-WROOM-32D, 4 MB Flash, **kein PSRAM**. Pinbelegung nach
[rroels/ulanzi_tc001_hardware](https://github.com/rroels/ulanzi_tc001_hardware),
zentral in [`src/hal/Board.h`](src/hal/Board.h):

| Teil | GPIO |
|---|---|
| LED-Matrix (WS2812B-Mini, 8×32, serpentine) | 32 |
| Taste links / Mitte / rechts (active low) | 26 / 27 / 14 |
| Lichtsensor GL5516 | 35 |
| Summer | 15 |
| Akkuspannung (Teiler ≈ 1.79) | 34 |
| SHT3x + DS1307 (I²C) | 21 / 22 |

## Bauen und flashen

> ⚠️ Das Flashen **überschreibt die vorhandene Firmware**, also auch AWTRIX
> samt aller Skripte und Icons. Vorher in der AWTRIX-Weboberfläche ein Backup
> ziehen. Zurück geht es über den
> [AWTRIX-Web-Flasher](https://blueforcer.github.io/awtrix-ng).

```bash
pio run                 # bauen
pio run -t upload       # flashen
pio device monitor
```

Der CH340 der TC001 bricht bei 921600 Baud mit *„Invalid head of packet"* ab;
die `platformio.ini` steht deshalb auf 460800.

Stand: rund 1,2 MB von 1,875 MB der App-Partition, 52 kB RAM statisch.

## Erste Einrichtung

Ohne hinterlegtes WLAN spannt das Gerät den offenen Accesspoint
**`ulanzi-setup`** auf (192.168.4.1). Dort WLAN eintragen und speichern — das
Gerät startet neu und verbindet sich. Danach ist alles Weitere unter
`http://ulanzi.local` erreichbar.

Alternativ lässt sich [`data/config.example.json`](data/config.example.json)
ausfüllen, nach `data/config.json` kopieren und mit `pio run -t uploadfs`
aufspielen. **Diese Datei ist per `.gitignore` ausgeschlossen** — sie enthält
Klartext-Zugangsdaten.

### Zugangsdaten, die manche Apps brauchen

| App | was | woher |
|---|---|---|
| `cowboy` | E-Mail + Passwort des Cowboy-Kontos | dein Konto |
| `hvv` | GTI-Benutzer + Passwort | kostenlos bei der [HVV-Schnittstelle](https://www.hvv.de/de/fahrplaene/abruf-fahrplaninfos/datenabruf) beantragen |
| `sprit` | Tankerkönig-Schlüssel | kostenlos auf [tankerkoenig.de](https://creativecommons.tankerkoenig.de/) |
| `muell` | Hausnummern-Kennung | im [Abfuhrkalender](https://www.stadtreinigung.hamburg/abfuhrkalender/) in der Adresszeile, Parameter `tx_srh_pickups[housenumber]` |
| `pollen` | DWD-Teilregion | 12 = Geest, Schleswig-Holstein und Hamburg |
| `pegel` | Stations-UUID | [Pegelonline](https://pegelonline.wsv.de/webservices/rest-api/v2/stations.json) |

Zugangsdaten liegen im Klartext auf LittleFS und werden über eine ungesicherte
HTTP-Oberfläche im lokalen Netz bearbeitet. Für ein Gerät auf dem Schreibtisch
ist das vertretbar; ins offene Netz gehört es nicht.

## HTTP-Schnittstelle

| Route | Zweck |
|---|---|
| `GET /api/state` | Sensoren, Helligkeit, aktive App, je App Zustand und Klartextstatus |
| `GET /api/screen` | Framebuffer als 256 × `0xRRGGBB`, zeilenweise |
| `POST /api/button` | `{"id":"left\|mid\|right","long":false}` — wie eine echte Taste |
| `POST /api/app` | `{"index":0}` — App direkt anspringen |
| `GET/POST /api/config` | Konfiguration lesen / ersetzen |
| `POST /api/refresh` | Daten sofort neu holen |
| `POST /api/reboot` | Neustart |

`GET /api/screen` ist mehr als Spielerei: damit lässt sich das Layout aus der
Ferne prüfen, ohne vor dem Gerät zu sitzen. Alle Panelbilder in dieser
Dokumentation sind so entstanden.

## Aufbau

```
src/
  hal/         Board (Pins), Panel (Matrix + Text), Buttons, Sensors
  display/     ButtonFx — die Rückmeldung an der Tastenspalte
  apps/        App-Schnittstelle, AppManager (Rotation + Datentask), acht Apps
  providers/   Datenbeschaffung, je Quelle ein Snapshot-Struct
  network/     WifiManager, WebUI
  config/      Konfiguration, persistiert als /config.json auf LittleFS
```

**Zwei Kerne.** Die Provider sind synchron; eine Cowboy-Anmeldung blockiert
mehrere Sekunden. Bei 40 Bildern je Sekunde wäre das ein Standbild. Deshalb
läuft die Datenbeschaffung als eigener Task auf Core 0, das Zeichnen im
`loop()` auf Core 1, und dazwischen liegt ein Mutex (`AppManager::Lock`). Jede
App kopiert ihren Snapshot unter der Sperre; `draw()` liest nur lokale Kopien
und fordert keinen Speicher an.

**Eine App ist ein Bildschirm.** `fetch()` holt Daten und darf dauern,
`draw()` malt aus dem, was im Speicher liegt. `ready()` entscheidet, ob die
Rotation die App überspringt, `accent()` gibt die Farbe der Tastenanimation,
`status()` liefert der Weboberfläche einen Satz Klartext.

### Zwei Fallen, die hier schon zugeschnappt sind

**Adafruit_NeoPixel taugt auf dem ESP32 nicht neben aktivem WLAN.** Es gab
sichtbare Bildstörungen. FastLED löst das — mit `FastLED.setDither(0)`, sonst
flimmert es, sobald `show()` nicht in exakt gleichen Abständen kommt.

**Adafruit_NeoMatrix quetscht Farben durch 16-Bit-565 plus Gammatabelle.**
Ein angegebenes `#00A040` kam als `#132213` zurück. Die Ausgabe läuft deshalb
über eine eigene `Adafruit_GFX`-Ableitung: der 16-Bit-Farbwert ist nur noch ein
Index in eine Palette echter 24-Bit-Farben, die `Panel::rgb()` pro Bild füllt.
Ein einzelnes „aktuelle Farbe"-Register reicht dafür nicht — Aufrufer legen
sich mehrere Farben vorab in Variablen, und dann gewönne immer die letzte.

### Zeichensatz

Alles ist UTF-8. Für die Matrix schreibt `Panel::text()` nach ASCII um: „Müll"
wird „Muell", „Beifuß" wird „Beifuss". Das ist keine Bequemlichkeit, sondern
die Hardware — weder die 5×7-Standardschrift noch TomThumb (3×5) haben Glyphen
jenseits von ASCII, und für eine Umlautpunktreihe fehlen auf 8 Pixeln Höhe
schlicht die Zeilen. Die Umschrift läuft in einen festen Puffer, damit `draw()`
nichts anfordert.

## Herkunft

Die Provider stammen aus einem eigenen, nicht veröffentlichten e-Ink-Dashboard
(ESP32-S3, vier 2,9"-Panels) und sind unverändert übernommen. Der Rest ist neu:
auf 296×128 in drei Farben passt eine Karte mit Adresse und Zeitstempel, auf
256 Pixel passt eine Zahl. Jedes Layout ist ein Neuentwurf, kein Port.

Beim Portieren sind zwei Fehler in den Providern aufgefallen, die dort schon
länger stillschweigend falsche Werte lieferten:

* **`HvvProvider`** führte U- und S-Bahnen als Bus. Die GTI-API meldet für
  Schienenverkehr `simpleType: "TRAIN"` und stellt das Verkehrsmittel erst in
  `shortInfo` bereit; die Typtabelle wertete `shortInfo` nur für Fernverkehr
  aus. Zusätzlich gibt es jetzt einen Rückfall auf den Liniennamen.
* **`PegelProvider`** las 0 cm bei korrektem Zeitstempel. Pegelonline liefert
  `"value": 510.0` als Fließkommazahl, und ArduinoJsons `variant | 0` gibt den
  Vorgabewert zurück, wenn der gespeicherte Typ kein Integer ist.

## Was fehlt

* Kein OTA-Update, obwohl die Partitionstabelle den zweiten Slot schon hat.
* Kein Ton, obwohl der Summer angeschlossen ist.
* Der DS1307 bleibt ungenutzt; die Zeit kommt per NTP.
* Keine Icons — alle Piktogramme sind aus Primitiven gezeichnet. Auf 8×8 ist
  das kürzer als jedes Bitmap, kostet kein Flash und kann nicht fehlschlagen.
* Keine Authentifizierung auf der Weboberfläche.

## Lizenz

MIT — siehe [LICENSE](LICENSE).

Dieses Projekt steht in keiner Verbindung zu Ulanzi, AWTRIX, Cowboy, dem HVV,
der Stadtreinigung Hamburg, Tankerkönig, dem DWD oder der WSV.
