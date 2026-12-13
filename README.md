# YIZHAN 4K Ultra HD — Custom Firmware (SigmaStar SSC8836 + Sony IMX415)

Modulare Open-Source-Firmware (C/C++) für die **YIZHAN 4K Ultra HD** Kamera auf Basis des SigmaStar SSC8836/SSC8629 SoCs (`armv7-a+fp`, `glibc 2.30`, Linux `4.9.227`).

## Meilensteine
- **Meilenstein 1 (`yizhan_probe`):** Framebuffer-Overlay (`/dev/fb0`, 1920×1080 ARGB8888), Eingabegeräte-Scanner (`/dev/input/event*` für Gehäusetasten & IR) sowie `libmi_*`-Ladeprüfung.
- **Meilenstein 2:** Eigene IMX415 → ISP → SCL → HDMI-Video-Pipeline + Fokus-Peaking & Digitalzoom.
- **Meilenstein 3:** Deutsches LVGL-OSD mit Fadenkreuz, kalibrierbarer Mess-Skala & Standbild/Split-Screen.
- **Meilenstein 4:** 4K-H.265-Aufnahme, JPEG-Snapshots, USB-UVC-Stream & Web-API.

## Build (Cross-Compile via GitHub Actions)
Jeder Push auf `main` baut automatisch über `.github/workflows/build.yml` (in einem `ubuntu:18.04`-Container für maximale `glibc`-Kompatibilität `<= 2.30`) und erzeugt ein fertiges `yizhan-4k-sdcard.zip`-Artefakt.
