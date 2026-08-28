#pragma once
namespace WebUI {
// Minimale Oberflaeche fuer den Piloten - bewusst als PROGMEM-Seite, damit
// noch kein `pio run -t uploadfs` noetig ist:
//   GET  /            Konfigurationsseite
//   GET  /api/state   Laufzeitzustand
//   GET  /api/config  Konfiguration (inkl. Zugangsdaten)
//   POST /api/config  Konfiguration ersetzen
//   POST /api/refresh aktive App sofort neu laden
//   POST /api/reboot
void begin();
}
