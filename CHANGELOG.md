# Changelog

## v2.2.0 – OpenScopeOS 4K & OpenScopeOS Studio (2026-12-26)

### Highlights
- **Einheitliches Branding:** Firmware/OSD, Windows-App, GitHub-Repository (`Daddelgreis74/OpenScopeOS-4K`) und alle Release-Pakete sind vollständig auf **OpenScopeOS 4K** und **OpenScopeOS Studio** vereinheitlicht.
- **Neue Release-Pakete:** `openscopeos-update.tar.gz`, `openscopeos-4k-sdcard.zip`, `OpenScopeOS-Studio-Setup-2.2.0.exe` und `OpenScopeOS-Studio-Portable.exe`.
- **Abwärtskompatibel:** Das Self-Update (`demo.sh`) erkennt `openscopeos-update.tar.gz`, `scopeos-update.tar.gz` und `yizhan-update.tar.gz`.

---

## v2.1.0 – Rebranding zu ScopeOS 4K & ScopeOS Studio (2026-12-25)

### Highlights
- **Neuer Projektname:** Die Firmware läuft ab sofort unter dem Namen **ScopeOS 4K**, die Windows-Desktop-App unter **ScopeOS Studio** (`Daddelgreis74/scopeos-4k`).
- **Einheitliche Release-Pakete:** `scopeos-update.tar.gz`, `scopeos-4k-sdcard.zip`, `ScopeOS-Studio-Setup-2.1.0.exe` und `ScopeOS-Studio-Portable.exe`.
- **Abwärtskompatibel:** Das Self-Update (`demo.sh`) erkennt ab `v2.1.0` sowohl `scopeos-update.tar.gz` als auch `yizhan-update.tar.gz`.

---

## v2.0.1 – USB-Netzwerk-Umschalter im HDMI-Menü (2026-12-15)

### Highlights
- **Software-Schalter im HDMI-Menü (`USB-Modus`):** Direktes Umschalten zwischen **`Normal`** (automatisch USB-Webcam / Maus & Tastatur) und **`Netzwerk`** (USB-RNDIS `192.168.10.1` mit Telnet, FTP & Web-UI) — persistent im internen `/customer`-Flash ohne SD-Karte.
- **Neuer Menüpunkt `Kamera Neustart`:** Bequemer Neustart direkt aus dem HDMI-Menü nach dem Umschalten.
- **Status-Badge `NET 192.168.10.1`:** Gut sichtbare Anzeige in der oberen Statusleiste, solange der USB-Netzwerk-Modus aktiv ist.

---

## v2.0.0 – Native Open-Source Camera Engine (`yizhan_engine`) (2026-12-14)

### Highlights
- **100 % eigenständige Kamera-Engine (`yizhan_engine`, komplett ohne `cardv`):**
  - Direkte Hardware-Anbindung an das SigmaStar Mercury6 MI SDK (`MI_SNR → MI_VIF → MI_ISP + CUS3A → MI_SCL → MI_DISP → MI_HDMI 1080p60`).
  - Läuft vollständig eigenständig aus dem internen SPI-NOR-Flash (keine dauerhafte SD-Karte nötig; Einstellungen persistent in `/customer/yizhan_app.cfg`).
  - Automatische MIPI-Sensor-Erkennung: **GalaxyCore GC8613 (3840×2160 4K)** + `/bootconfig/iqfile/isp_api_8613.bin` (inkl. Fallback für `imx317`, `OS08A10`, `imx415`).
- **Exakt kalibrierte 6 Gehäusetasten & 13 IR-Tasten:**
  - `☰` Menü | `▲ / 🔍+` Zoom + | `❄` Natives **Standbild** (`MI_DISP_PauseInputPort`) | `◀ / 🎥` 4K-Video | `▼ / 🔍−` Zoom − | `OK / 📷 / ▶` 4K-Foto.
- **USB-Maus (inkl. Scrollrad) & USB-Tastatur über Userspace-HID (`usbfs`):**
  - Eigener USB-HID-Treiber direkt über `/dev/bus/usb/` (ohne `usbhid.ko` im Kernel), inkl. HID-Report-Deskriptor-Parser für Scrollräder.
  - Automatische Umschaltung beim Booten zwischen **USB-Host-Modus** (Maus/Tastatur am Hub) und **USB-UVC 4K Webcam-Modus** (am PC).
  - Klickbare HDMI-Toolbar (`Menü`, `Foto`, `Video`, `Standbild`, `Messen`, `Zoom -/+`, `Raster`, `Hilfe`), **2-Punkt-Messwerkzeug** (`mm` / `µm`, bis zu 8 Linien) und **`F1` / `[Hilfe]`**-Tastatur-Overlay.
- **Natives 4K-Recording & USB-UVC:**
  - 4K-JPEG-Fotos (`MI_VENC_DEV_JPEG`) & 4K-H.264-Videos (`MI_VENC_DEV_H26X`) auf `/mnt/mmc/DCIM/`.
  - Nativer V4L2-USB-UVC-MJPEG-Streamer (`/dev/video0`) bis `3840×2160` für **YIZHAN 4K Studio `v2.0.0`**.

---

## v1.1.0 – YIZHAN 4K Studio Windows App & Stabilitäts-Update (2026-12-13)

### Highlights
- **YIZHAN 4K Studio (Windows Desktop App):** GPU-beschleunigtes Zero-Copy-Livebild (`4K`/`2K`/`1080p`/`720p`/`480p`), Zoom, Rotation, Farben/Kontrast/Schärfe, S/W & Negativ, 3D-Icon, Windows-Installer + Portable EXE und direkter GitHub-Auto-Updater.
- **Firmware-Fixes:** Fehlerhaften `HDR-Modus` (HDMI-Freeze) entfernt, `Spiegeln H` (`Mirror`) & `Spiegeln V` (`Flip`) behoben, automatisches Cloud-Packaging über GitHub Actions.

---

## v1.0.0 – Erstes vollständiges Release (2026-12-13)

### Highlights
- **Eigenständiges Flash-Image (`mtd2`):** Läuft komplett ohne eingelegte MicroSD-Karte direkt aus dem internen SPI-NOR-Flash.
- **Deutsches Mikroskop-OSD (`yizhan_app`):**
  - Flimmerfreies Double-Buffering auf `/dev/fb0` (`1920×1080`, 32 bpp ARGB8888).
  - 4 speicherbare Kalibrierungs-Profile (`Profil 1–4`) mit automatischer `1.0 mm` / `500 µm`-Maßstabsleiste und Vollraster (`#`).
  - Vollständiges deutsches Einstellungsmenü (`M`) mit Helligkeit, Kontrast, Sättigung, Schärfe, Rauschminderung, HDR, Bild drehen, 50/60 Hz, Farbeffekt (Normal / S-W / Negativ), Raster, Kalibrierungs-Profil und Statusleiste.
  - Unterstützung aller **6 Gehäusetasten** (`/dev/input/event1`) und aller **13 IR-Tasten** (`/dev/input/event0`).
- **Thingino-Style Self-Update (`yizhan_flash` & `sysupgrade`):**
  - Sicheres MTD-Flashing auf `/dev/mtd2` mit Gzip-Header-Check, SHA-256-Prüfung und 100 % Byte-für-Byte Read-Back-Verify.
  - Automatische Update-Erkennung beim Booten über MicroSD (`/mnt/mmc/yizhan-update.tar.gz`) und USB-Stick (`/mnt/usb/yizhan-update.tar.gz`).
- **4K-Pipeline-Optimierung (`default.ini`):**
  - Main-Stream auf natives 4K (`3840×2160`), H.265 Bitrate auf `30 Mbit/s` erhöht.
- **Entwickler-Modus (`devmode`) & Web-UI:**
  - Plug-and-Play USB-RNDIS unter Windows (`192.168.10.1`) via ConfigFS + `MSFT100`-Deskriptoren.
  - Deutsche Web-UI (`http://192.168.10.1/`) mit Live-Reglern und MicroSD-Download (`DCIM`).
