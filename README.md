# OpenScopeOS 4K – Open-source firmware for 4K microscope cameras (`v2.2.0`)

A 100% standalone C++ camera engine (`yizhan_engine` — completely independent of manufacturer-provided `cardv` / `zkgui` software) featuring a Thingino-inspired self-update system. Designed for 4K digital microscope cameras based on the **SigmaStar SSC8836 / Mercury6** platform (including the **YIZHAN 4K Ultra HD** model, board revision `ZS_ISP_4K6_HUUKA_V1.0`, and **GalaxyCore GC8613 4K sensor**; running **Linux `4.9.227`**, `armv7-a+fp`, `glibc 2.30`).

The system operates **entirely without a MicroSD card**, running directly from the internal 16 MB SPI NOR flash (`mtd2`, with settings persisted in `/customer/yizhan_app.cfg`). Upon booting, it automatically toggles between **USB UVC webcam mode** (for direct connection to a PC via **OpenScopeOS Studio**) and **USB host mode** (supporting a mouse and keyboard via a USB-C hub). It also supports self-updates via **MicroSD card or USB flash drive** (using `openscopeos-update.tar.gz`; backward-compatible with `scopeos-update.tar.gz` and `yizhan-update.tar.gz`). > **Repository:** [`Daddelgreis74/OpenScopeOS-4K`](https://github.com/Daddelgreis74/OpenScopeOS-4K) · **PC App:** **OpenScopeOS Studio** (`pc-app/`)

---

## Screenshots

### Microscope OSD (German) (`/dev/fb0`, 1920×1080 ARGB8888)
![Microscope OSD (German)](docs/screenshots/osd_preview.png)

### Web UI (German) in `devmode` (`http://192.168.10.1/`)
![Web UI (German)](docs/screenshots/web_ui.png)

### Supported 13-button IR remote control
![IR remote control](docs/screenshots/ir_remote.jpg)

---

## Hardware Platform (`ZS_ISP_4K6_HUUKA_V1.0`)

| Component | Detail |
| :--- | :--- |
| **Board Revision** | `ZS_ISP_4K6_HUUKA_V1.0` (Silkscreen date `250519`) |
| **SoC** | SigmaStar SSC8836 / Mercury6 (Dual-core ARMv7-A `armv7l`, VFPv3-D16, 45° BGA, OEM laser-etched marking) |
| **Flash** | 16 MB SPI-NOR (SOIC-8, `/dev/mtd2` RootFS + `/customer` JFFS2) |
| **Kernel & SDK** | Linux `4.9.227` (`#1183 SMP PREEMPT`), MI SDK `20220606` |
| **Sensor** | `gc8613_MIPI` (GalaxyCore GC8613, 4K `3840×2160 @ 30 FPS`, 10-bit Bayer) + `isp_api_8613.bin` |
| **Encoder** | `mi_venc` (`chagall.bin`, 4K H.264 `20 Mbit/s` & 4K JPEG / USB-UVC MJPEG) |
| **Display / OSD** | HDMI `1080p60` + Framebuffer `/dev/fb0` (`1920×1080`, 32 bpp ARGB8888) |
| **Debug UART** | `G  TX  RX  G` (3.3V TTL on the underside of the board) |
| **Voltage Rails** | `0V9C`, `0V9P`, `1V5`, `1V8`, `24.000 MHz` crystal at the sensor |
| **Input** | `/dev/input/event0` (`mstar ir`, 13 buttons), `/dev/input/event1` (`soc:adc-keys` / `keyAD`, 6 buttons), USB mouse & USB keyboard (userspace HID via `/dev/bus/usb/`) |

### PCB & Pinout (`ZS_ISP_4K6_HUUKA_V1.0`)

| Top side (SoC, flash, FFC connectors) | Underside (`G TX RX G` UART, regulators, `keyAD`) |
| :---: | :---: |
| ![PCB top side ZS_ISP_4K6_HUUKA_V1.0](docs/hardware/pcb_top.jpg) | ![PCB Underside ZS_ISP_4K6_HUUKA_V1.0](docs/hardware/pcb_bottom.jpg) |

- **`HD`** (top): FFC ribbon cable to the HDMI, USB-C, and MicroSD board
- **`KC`** (left): FFC ribbon cable to the 6 chassis buttons (`keyAD`) & IR receiver
- **`sensor` / `CR`** (bottom): FFC ribbon cable to the **GalaxyCore GC8613** 4K sensor
- **To the right of the SoC:** Unpopulated 6-pin pad with 2 mounting pads (potential second USB port `Sstar-ehci-2`)
- **At the bottom on the back:** Easily accessible **`G TX RX G`** 3.3V UART pads for a serial U-Boot/Linux console

---

## Features (`v2.0.0`)

- **Native C++ camera engine (`yizhan_engine`):** Directly controls the pipeline `MI_SNR → MI_VIF → MI_ISP + CUS3A → MI_SCL → MI_DISP → MI_HDMI` & `MI_VENC` (bypassing `cardv`), including automatic MIPI sensor detection (`GC8613`, `IMX317`, `OS08A10`, `IMX415`).
- **USB mouse (including scroll wheel) & USB keyboard without kernel modules:** Custom userspace USB HID driver via Linux `usbfs` (`/dev/bus/usb/`), featuring an HID report descriptor parser. Clickable HDMI toolbar, 2-point measurement (`mm` / `µm`, up to 8 lines), and `F1` / `[Help]` keyboard overlay.
- **4 storable calibration profiles (`Profile 1–4`):** Custom `px/mm` values ​​for each magnification level, saved in `/customer/yizhan_app.cfg`, featuring an automatic `1.0 mm` / `500 µm` scale bar and a full-screen grid (`#` key).
- **Complete button & IR mapping (19 buttons):**
- **Housing buttons (`event1`, mapped precisely to the printed icons):** `116` (`☰` Menu), `103` (`▲ / 🔍+` Up / Zoom +), `28` (`❄` Native freeze-frame via `MI_DISP_PauseInputPort`), `105` (`◀ / 🎥` 4K Video / Value −), `108` (`▼ / 🔍−` Down / Zoom −), `106` (`OK / 📷 / ▶` 4K Photo / Value +). 
- **IR remote control (`event0`):**

| # | Button | IR Scan Code | Linux Keycode | Function |
| :-: | :--- | :--- | :--- | :--- |
| 01 | Camera | `0x45` | `142` | Photo (`capture`) |
| 02 | Video | `0x47` | `398` | Start/stop recording (`rec 1/0`) |
| 03 | ▲ / Zoom + | `0x40` | `82` | Zoom + / Menu up |
| 04 | − | `0x07` | `139` | EV − / Decrease value |
| 05 | **M** | `0x15` | `114` | German settings menu |
| 06 | **+ OK** | `0x09` | `469` | EV + / Increase value |
| 07 | ▼ / Zoom − | `0x19` | `403` | Zoom − / Menu down |
| 08 | **Auto** (WB) | `0x0c` | `62` | White balance
