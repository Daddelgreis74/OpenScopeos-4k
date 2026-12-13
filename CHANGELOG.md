# Changelog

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
