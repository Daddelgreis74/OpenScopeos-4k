# YIZHAN 4K Ultra HD – Eigene deutsche Mikroskop-Firmware (`v1.0.0`)

Eigenständige, flimmerfreie C++-Firmware und Thingino-inspiriertes Self-Update-System für die **YIZHAN 4K Ultra HD** Digitalmikroskop-Kamera (**SigmaStar SSC8836 / SSC8629**, **GalaxyCore GC8613 4K Sensor**, **Linux `4.9.227`**, `armv7-a+fp`, `glibc 2.30`).

Läuft **komplett ohne MicroSD-Karte** direkt aus dem internen Flash (`mtd2`), unterstützt automatische Updates per **MicroSD-Karte oder USB-Stick** (`yizhan-update.tar.gz`) sowie einen optionalen **USB-RNDIS-Entwicklermodus** (`192.168.10.1`) mit deutscher Web-UI, Telnet und FTP.

---

## Screenshots

### Deutsches Mikroskop-OSD (`/dev/fb0`, 1920×1080 ARGB8888)
![Deutsches Mikroskop-OSD](docs/screenshots/osd_preview.png)

### Deutsche Web-UI im `devmode` (`http://192.168.10.1/`)
![Deutsche Web-UI](docs/screenshots/web_ui.png)

### Unterstützte 13-Tasten-IR-Fernbedienung
![IR-Fernbedienung](docs/screenshots/ir_remote.jpg)

---

## Hardware-Plattform

| Komponente | Detail |
| :--- | :--- |
| **SoC** | SigmaStar SSC8836 / SSC8629 (Dual-Core ARMv7-A `armv7l`, VFPv3-D16) |
| **Kernel** | Linux `4.9.227` (`#1183 SMP PREEMPT`) |
| **Sensor** | `gc8613_MIPI` (4K `3840×2160 @ 30 FPS`, 10-Bit Bayer) |
| **Encoder** | `mi_venc` (`chagall.bin`, H.265 `30 Mbit/s` in `default.ini`) |
| **Display / OSD** | HDMI `1080p60` + Framebuffer `/dev/fb0` (`1920×1080`, 32 bpp ARGB8888) |
| **Eingabe** | `/dev/input/event0` (`mstar ir`, 13 Tasten) + `/dev/input/event1` (`soc:adc-keys`, 6 Tasten) |

---

## Features (`v1.0.0`)

- **Deutsches Double-Buffered OSD (`yizhan_app`):** Ersetzt `zkgui` vollständig; steuert die Live-Pipeline direkt über `/tmp/cardv_fifo`.
- **4 speicherbare Kalibrierungs-Profile (`Profil 1–4`):** Eigene `px/mm`-Werte je Vergrößerung, gespeichert in `/mnt/mmc/custom/yizhan_app.cfg`, mit automatischer `1.0 mm` / `500 µm`-Maßstabsleiste und Vollraster (`#`-Taste).
- **Vollständige Tasten- & IR-Belegung (19 Tasten):**
  - **Gehäusetasten (`event1`):** `103` (Hoch/Zoom+), `108` (Runter/Zoom−), `105` (Links/−), `106` (Rechts/+ OK), `28` (Menü), `116` (Power/Zurück).
  - **IR-Fernbedienung (`event0`):**

| # | Taste | IR-Scancode | Linux Keycode | Funktion |
| :-: | :--- | :--- | :--- | :--- |
| 01 | Kamera | `0x45` | `142` | Foto (`capture`) |
| 02 | Video | `0x47` | `398` | Aufnahme Start/Stopp (`rec 1/0`) |
| 03 | ▲ / Zoom + | `0x40` | `82` | Zoom + / Menü hoch |
| 04 | − | `0x07` | `139` | EV − / Wert verringern |
| 05 | **M** | `0x15` | `114` | Deutsches Einstellungsmenü |
| 06 | **+ OK** | `0x09` | `469` | EV + / Wert erhöhen |
| 07 | ▼ / Zoom − | `0x19` | `403` | Zoom − / Menü runter |
| 08 | **Auto** (WB) | `0x0c` | `62` | Weißabgleich Auto (`wb 0`) |
| 09 | **#** | `0x18` | `60` | Aus → Fadenkreuz → Mess-Skala → Vollraster |
| 10 | **AE** | `0x5e` | `64` | Belichtung Auto (`3a 1`) |
| 11 | **Once** (WB) | `0x08` | `471` | Einzel-Weißabgleich (`onepushawb`) |
| 12 | **❄** | `0x1c` | `470` | Standbild / Split Links / Split Rechts (`testfreeze 0..3`) |
| 13 | **ME** | `0x5a` | `113` | Belichtung Manuell (`3a 0`) |

---

## Thingino-Style Update-System (`yizhan_flash` & `sysupgrade`)

Nach einmaligem Einspielen des Basis-Images ist kein SPI-Programmer mehr nötig:

- **Automatisches Update beim Booten:**
  Lege `yizhan-update.tar.gz` auf eine FAT32-**MicroSD-Karte** (`/yizhan-update.tar.gz`) oder einen **USB-Stick** (`/yizhan-update.tar.gz`) und starte die Kamera.
  `demo.sh` ruft automatisch `sysupgrade` auf:
  1. Entpackt das Paket nach `/tmp/sysupgrade_work`
  2. Prüft **SHA-256** (`rootfs.cpio.gz.sha256`) und **Gzip-Integrität** (`gzip -t`)
  3. Löscht, beschreibt und verifiziert `/dev/mtd2` **Byte-für-Byte** über `yizhan_flash`
  4. Benennt das Paket in `yizhan-update.tar.gz.done` um und startet neu
- **Manuelles Update im Betrieb (Telnet):**
  ```sh
  sysupgrade /mnt/mmc/yizhan-update.tar.gz
  ```

---

## Entwickler-Modus (`devmode`) & Web-UI

Lege auf einer FAT32-MicroSD-Karte unter `custom/` die Dateien `boot.sh`, `www/` und eine leere Datei `devmode` (ohne Endung) ab.
Beim Booten startet die Kamera über **ConfigFS + Microsoft-OS-Deskriptoren (`MSFT100` / `RNDIS`)** automatisch als USB-Netzwerkkarte (`192.168.10.1`):
- **Web-UI:** `http://192.168.10.1/` (Kamera-Steuerung, Bildregler & MicroSD-Dateidownload)
- **Telnet:** `telnet 192.168.10.1` (`root`, ohne Passwort)
- **FTP:** `ftp://192.168.10.1` (Vollzugriff auf `/`)

---

## Build (GitHub Actions Cross-Compile)

Jeder Push auf `main` und jeder `v*`-Tag baut über `.github/workflows/build.yml` im `ubuntu:18.04`-Container (`g++-arm-linux-gnueabihf`, `glibc 2.27` → 100 % kompatibel zu `glibc 2.30`) die Binaries `yizhan_app`, `yizhan_flash` und `yizhan_probe` und schnürt `yizhan-4k-sdcard.zip`.

Mit `scripts/pack_firmware.ps1` wird daraus das Flash-Update `yizhan-update.tar.gz` sowie das vollständige 16-MiB-SPI-Image erzeugt.

---

## YIZHAN 4K Studio (Windows USB-PC-App in `pc-app/`)

Unter `pc-app/` liegt die dazugehörige deutsche Desktop-App (**Electron**) für den USB-UVC-Betrieb am PC:
- **Live-Ansicht & Steuerung:** Zoom (`+`/`−` & Mausrad, Panning), `90°`-Drehen, Spiegeln (`H`/`V`), Standbild, Split-Screen-Referenzvergleich.
- **Bildbearbeitung in Echtzeit:** Positiv/Negativ, Schwarz/Weiß, Helligkeit, Kontrast, Sättigung, Schärfe-Filter, Auto-1-Klick-Weißabgleich + RGB-Regler, **Echtzeit-Fokus-Peaking** (Rot/Grün/Cyan).
- **Messen & Aufnehmen:** Strecke (`mm`/`µm`), Winkel (`°`), Kreis (`Ø`/`mm²`), 4 Kalibrierungs-Profile (`P1–P4`), Foto-Snapshot (PNG mit/ohne Overlay) & Video-Aufnahme (WebM).
- **Cloud-Build:** `.github/workflows/build-pc-app.yml` baut automatisch `YIZHAN-4K-Studio-Portable.exe` mit Node.js LTS (`lts/*`).

