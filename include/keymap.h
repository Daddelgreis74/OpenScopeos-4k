#pragma once
#include <cstdint>

enum class Action {
    None = 0,
    Photo,          // Kamera / Foto
    Video,          // Video-Aufnahme
    UpZoomIn,       // Hoch / Zoom +
    DownZoomOut,    // Runter / Zoom -
    LeftMinus,      // Links / -
    RightPlusOk,    // Rechts / + OK
    Menu,           // M (Menü)
    PowerBack,      // Power / Zurück
    WbAuto,         // Weißabgleich Auto
    WbOnce,         // Weißabgleich Once (Einzel-Abgleich)
    GridToggle,     // # (Fadenkreuz / Mess-Raster)
    FreezeToggle,   // * (Standbild / Einfrieren)
    ExposureAuto,   // AE (Belichtung Auto)
    ExposureManual  // ME (Belichtung Manuell)
};

// Gehäusetasten (/dev/input/event1, soc:adc-keys)
// Kalibriert am echten Gerät (von oben links nach unten rechts):
//   [116: ☰]   [103: ▲/🔍+]  [28: ❄]
//   [105: ◀/🎥] [108: ▼/🔍−]  [106: OK/📷/▶]
inline Action map_adc_key(uint16_t code) {
    switch (code) {
        case 116: return Action::Menu;         // Oben links: ☰
        case 103: return Action::UpZoomIn;     // Oben Mitte: ▲ / 🔍+
        case 28:  return Action::FreezeToggle; // Oben rechts: ❄
        case 105: return Action::LeftMinus;    // Unten links: ◀ / 🎥
        case 108: return Action::DownZoomOut;  // Unten Mitte: ▼ / 🔍−
        case 106: return Action::RightPlusOk;  // Unten rechts: OK / 📷 / ▶
        default:  return Action::None;
    }
}

// IR-Fernbedienung (/dev/input/event0, mstar ir)
inline Action map_ir_key(uint16_t code) {
    switch (code) {
        case 142: return Action::Photo;          // #01 (0x45)
        case 398: return Action::Video;          // #02 (0x47)
        case 82:  return Action::UpZoomIn;       // #03 (0x40)
        case 139: return Action::LeftMinus;      // #04 (0x07)
        case 114: return Action::Menu;           // #05 (0x15)
        case 469: return Action::RightPlusOk;    // #06 (0x09)
        case 403: return Action::DownZoomOut;    // #07 (0x19)
        case 62:  return Action::WbAuto;         // #08 (0x0c)
        case 60:  return Action::GridToggle;     // #09 (0x18)
        case 64:  return Action::ExposureAuto;   // #10 (0x5e)
        case 471: return Action::WbOnce;         // #11 (0x08)
        case 470: return Action::FreezeToggle;   // #12 (0x1c)
        case 113: return Action::ExposureManual; // #13 (0x5a)
        default:  return Action::None;
    }
}

inline const char* action_name(Action a) {
    switch (a) {
        case Action::Photo:          return "Foto";
        case Action::Video:          return "Video";
        case Action::UpZoomIn:       return "Hoch / Zoom +";
        case Action::DownZoomOut:    return "Runter / Zoom -";
        case Action::LeftMinus:      return "Links / -";
        case Action::RightPlusOk:    return "Rechts / + OK";
        case Action::Menu:           return "Menü (M)";
        case Action::PowerBack:      return "Power / Zurück";
        case Action::WbAuto:         return "Weißabgleich Auto";
        case Action::WbOnce:         return "Weißabgleich Once";
        case Action::GridToggle:     return "Fadenkreuz / Raster (#)";
        case Action::FreezeToggle:   return "Standbild (*)";
        case Action::ExposureAuto:   return "Belichtung Auto (AE)";
        case Action::ExposureManual: return "Belichtung Manuell (ME)";
        default:                     return "Unbekannt";
    }
}
