# OpenScopeOS 4K – Open-Source-Firmware für 4K-Mikroskopkameras (`v2.2.0`)

100 % eigenständige C++-Kamera-Engine (`yizhan_engine`, komplett ohne Hersteller-`cardv` / `zkgui`) und Thingino-inspiriertes Self-Update-System für 4K-Digitalmikroskop-Kameras auf Basis von **SigmaStar SSC8836 / Mercury6** (u. a. **YIZHAN 4K Ultra HD**, **Board-Revision `ZS_ISP_4K6_HUUKA_V1.0`**, **GalaxyCore GC8613 4K Sensor**, **Linux `4.9.227`**, `armv7-a+fp`, `glibc 2.30`).

Läuft **komplett ohne MicroSD-Karte** direkt aus dem internen 16-MB-SPI-NOR-Flash (`mtd2`, Einstellungen persistent in `/customer/yizhan_app.cfg`), schaltet beim Booten automatisch zwischen **USB-UVC-Webcam** (direkt am PC für **OpenScopeOS Studio**) und **USB-Host-Modus** (Maus & Tastatur am USB-C-Hub) um und unterstützt Self-Updates per **MicroSD-Karte oder USB-Stick** (`openscopeos-update.tar.gz`, abwärtskompatibel zu `scopeos-update.tar.gz` & `yizhan-update.tar.gz`).

> **Repository:** [`Daddelgreis74/OpenScopeOS-4K`](https://github.com/Daddelgreis74/OpenScopeOS-4K) · **PC-App:** **OpenScopeOS Studio** (`pc-app/`)

---

## Screenshots

### Deutsches Mikroskop-OSD (`/dev/fb0`, 1920×1080 ARGB8888)
![Deutsches Mikroskop-OSD](docs/screenshots/osd_preview.png)

### Deutsche Web-UI im `devmode` (`http://192.168.10.1/`)
![Deutsche Web-UI](docs/screenshots/web_ui.png)

### Unterstützte 13-Tasten-IR-Fernbedienung
![IR-Fernbedienung](docs/screenshots/ir_remote.jpg)

---

## Hardware-Plattform (`ZS_ISP_4K6_HUUKA_V1.0`)

| Komponente | Detail |
| :--- | :--- |
| **Board-Revision** | `ZS_ISP_4K6_HUUKA_V1.0` (Silkscreen-Datum `250519`) |
| **SoC** | SigmaStar SSC8836 / Mercury6 (Dual-Core ARMv7-A `armv7l`, VFPv3-D16, 45° BGA, OEM-gelaserte Markierung) |
| **Flash** | 16 MB SPI-NOR (SOIC-8, `/dev/mtd2` RootFS + `/customer` JFFS2) |
| **Kernel & SDK** | Linux `4.9.227` (`#1183 SMP PREEMPT`), MI SDK `20220606` |
| **Sensor** | `gc8613_MIPI` (GalaxyCore GC8613, 4K `3840×2160 @ 30 FPS`, 10-Bit Bayer) + `isp_api_8613.bin` |
| **Encoder** | `mi_venc` (`chagall.bin`, 4K H.264 `20 Mbit/s` & 4K JPEG / USB-UVC MJPEG) |
| **Display / OSD** | HDMI `1080p60` + Framebuffer `/dev/fb0` (`1920×1080`, 32 bpp ARGB8888) |
| **Debug-UART** | `G  TX  RX  G` (3,3 V TTL auf der Platinenunterseite) |
| **Spannungsschienen** | `0V9C`, `0V9P`, `1V5`, `1V8`, `24.000 MHz` Quarz am Sensor |
| **Eingabe** | `/dev/input/event0` (`mstar ir`, 13 Tasten), `/dev/input/event1` (`soc:adc-keys` / `keyAD`, 6 Tasten), USB-Maus & USB-Tastatur (Userspace-HID via `/dev/bus/usb/`) |

### Platine & Pinout (`ZS_ISP_4K6_HUUKA_V1.0`)

| Oberseite (SoC, Flash, FFC-Anschlüsse) | Unterseite (`G TX RX G` UART, Regler, `keyAD`) |
| :---: | :---: |
| ![Platine Oberseite ZS_ISP_4K6_HUUKA_V1.0](docs/hardware/pcb_top.jpg) | ![Platine Unterseite ZS_ISP_4K6_HUUKA_V1.0](docs/hardware/pcb_bottom.jpg) |

- **`HD`** (oben): FFC-Flachband zum HDMI-, USB-C- und MicroSD-Board
- **`KC`** (links): FFC-Flachband zu den 6 Gehäusetasten (`keyAD`) & IR-Empfänger
- **`sensor` / `CR`** (unten): FFC-Flachband zum **GalaxyCore GC8613** 4K-Sensor
- **Rechts vom SoC:** Unbestücktes 6-Pin-Pad mit 2 Haltepads (möglicher zweiter USB-Port `Sstar-ehci-2`)
- **Unten auf der Rückseite:** Frei zugängliche **`G TX RX G`** 3,3-V-UART-Pads für serielle U-Boot-/Linux-Konsole

---

## Features (`v2.0.0`)

- **Native C++-Kamera-Engine (`yizhan_engine`):** Steuert `MI_SNR → MI_VIF → MI_ISP + CUS3A → MI_SCL → MI_DISP → MI_HDMI` & `MI_VENC` direkt ohne `cardv`, inkl. automatischer MIPI-Sensor-Erkennung (`GC8613`, `IMX317`, `OS08A10`, `IMX415`).
- **USB-Maus (inkl. Scrollrad) & USB-Tastatur ohne Kernel-Modul:** Eigener Userspace-USB-HID-Treiber über Linux `usbfs` (`/dev/bus/usb/`) mit HID-Report-Deskriptor-Parser; klickbare HDMI-Toolbar, 2-Punkt-Messung (`mm` / `µm`, bis zu 8 Linien) und `F1` / `[Hilfe]`-Tastatur-Overlay.
- **4 speicherbare Kalibrierungs-Profile (`Profil 1–4`):** Eigene `px/mm`-Werte je Vergrößerung, gespeichert in `/customer/yizhan_app.cfg`, mit automatischer `1.0 mm` / `500 µm`-Maßstabsleiste und Vollraster (`#`-Taste).
- **Vollständige Tasten- & IR-Belegung (19 Tasten):**
  - **Gehäusetasten (`event1`, exakt auf die aufgedruckten Symbole kalibriert):** `116` (`☰` Menü), `103` (`▲ / 🔍+` Hoch / Zoom +), `28` (`❄` Natives Standbild via `MI_DISP_PauseInputPort`), `105` (`◀ / 🎥` 4K-Video / Wert −), `108` (`▼ / 🔍−` Runter / Zoom −), `106` (`OK / 📷 / ▶` 4K-Foto / Wert +).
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
  Lege `openscopeos-update.tar.gz` (bei bestehenden `v2.0.x`-Installationen einmalig in `yizhan-update.tar.gz` umbenannt; ab `v2.1.0` auch `scopeos-update.tar.gz`) auf eine FAT32-**MicroSD-Karte** oder einen **USB-Stick** und starte die Kamera.
  `demo.sh` ruft automatisch `sysupgrade` auf:
  1. Entpackt das Paket nach `/tmp/sysupgrade_work`
  2. Prüft **SHA-256** (`rootfs.cpio.gz.sha256`) und **Gzip-Integrität** (`gzip -t`)
  3. Löscht, beschreibt und verifiziert `/dev/mtd2` **Byte-für-Byte** über `yizhan_flash`
  4. Benennt das Paket in `*.tar.gz.done` um und startet neu
- **Manuelles Update im Betrieb (Telnet):**
  ```sh
  sysupgrade /mnt/mmc/openscopeos-update.tar.gz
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

Jeder Push auf `main` und jeder `v*`-Tag baut über `.github/workflows/build.yml` im `ubuntu:18.04`-Container (`g++-arm-linux-gnueabihf`, `glibc 2.27` → 100 % kompatibel zu `glibc 2.30`) die Binaries `yizhan_engine`, `yizhan_app`, `yizhan_flash` und `yizhan_probe` und schnürt `openscopeos-4k-sdcard.zip` sowie `openscopeos-update.tar.gz`.

---

## OpenScopeOS Studio (Windows USB-PC-App in `pc-app/`)

Unter `pc-app/` liegt die dazugehörige deutsche Desktop-App (**Electron**) für den USB-UVC-Betrieb am PC:
- **Live-Ansicht & Steuerung:** Zoom (`+`/`−` & Mausrad, Panning), `90°`-Drehen, Spiegeln (`H`/`V`), Standbild, Split-Screen-Referenzvergleich.
- **Bildbearbeitung in Echtzeit:** Positiv/Negativ, Schwarz/Weiß, Helligkeit, Kontrast, Sättigung, Schärfe-Filter, Auto-1-Klick-Weißabgleich + RGB-Regler, **Echtzeit-Fokus-Peaking** (Rot/Grün/Cyan).
- **Messen & Aufnehmen:** Strecke (`mm`/`µm`), Winkel (`°`), Kreis (`Ø`/`mm²`), 4 Kalibrierungs-Profile (`P1–P4`), Foto-Snapshot (PNG mit/ohne Overlay) & Video-Aufnahme (WebM).
- **Cloud-Build:** `.github/workflows/build-pc-app.yml` baut automatisch `OpenScopeOS-Studio-Setup-2.2.0.exe` (NSIS-Installer mit Desktop-Verknüpfung & GitHub-Auto-Updater) und `OpenScopeOS-Studio-Portable.exe` mit Node.js LTS (`lts/*`).

