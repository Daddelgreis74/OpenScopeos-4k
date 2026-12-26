#!/usr/bin/env python3
"""Pack a Thingino-style yizhan-update.tar.gz from base_rootfs.cpio.gz and dist/custom."""

import gzip
import hashlib
import io
import os
import sys
import tarfile

DEMO_SH = """pidof yizhan_engine >/dev/null 2>&1 && return 0 2>/dev/null
pidof cardv >/dev/null 2>&1 && return 0 2>/dev/null
insmod /bootconfig/modules/4.9.227/mhal.ko
#misc_mod_list
insmod /bootconfig/modules/4.9.227/mi_common.ko
insmod /bootconfig/modules/4.9.227/mi_sys.ko  default_config_path="/bootconfig" config_ini_path="/bootconfig/config.ini" config_pq_path="/bootconfig/config.ini" cmdQBufSize=3072 logBufSize=256
insmod /bootconfig/modules/4.9.227/mi_sensor.ko
insmod /bootconfig/modules/4.9.227/mi_gfx.ko
insmod /bootconfig/modules/4.9.227/mi_rgn.ko
insmod /bootconfig/modules/4.9.227/mi_fb.ko
insmod /bootconfig/modules/4.9.227/mi_scl.ko
insmod /bootconfig/modules/4.9.227/mi_vdec.ko
insmod /bootconfig/modules/4.9.227/mi_hdmi.ko
insmod /bootconfig/modules/4.9.227/mi_isp.ko
insmod /bootconfig/modules/4.9.227/mi_shadow.ko
insmod /bootconfig/modules/4.9.227/mi_jpd.ko
insmod /bootconfig/modules/4.9.227/mi_ao.ko
insmod /bootconfig/modules/4.9.227/mi_ai.ko
insmod /bootconfig/modules/4.9.227/mi_panel.ko
insmod /bootconfig/modules/4.9.227/mi_disp.ko
insmod /bootconfig/modules/4.9.227/mi_vif.ko
insmod /bootconfig/modules/4.9.227/mi_venc.ko fw_path="/bootconfig/venc_fw/chagall.bin" max_h26x_width=4608 max_h26x_height=2592
#mi module
major=`cat /proc/devices | busybox awk "\\$2==\\"mi_poll\\" {print \\$1}"`
busybox mknod /dev/mi_poll c $major 0
insmod /bootconfig/modules/4.9.227/imx415_MIPI.ko chmap=1 lane_num=4
echo 31 > sys/class/mstar/msys/booting_time

echo 32 > sys/class/mstar/msys/booting_time
source /bootconfig/misc_profile.sh
echo /bootconfig/iqfile > /sys/devices/virtual/mstar/ispmid0/isproot
echo 1 > /proc/sys/kernel/softlockup_panic
insmod /bootconfig/modules/4.9.227/mtd.ko
insmod /bootconfig/modules/4.9.227/cmdlinepart.ko
insmod /bootconfig/modules/4.9.227/mtd_blkdevs.ko
insmod /bootconfig/modules/4.9.227/mtdblock.ko
insmod /bootconfig/modules/4.9.227/jffs2.ko
insmod /bootconfig/modules/4.9.227/kdrv_spinor.ko
insmod /bootconfig/modules/4.9.227/adc-keys.ko
mount -t jffs2 mtd:customer /customer

echo 33 > sys/class/mstar/msys/booting_time
/customer/wifi/update_uikey.sh
/bootconfig/bin/check_cgi_config.sh
nvconf update 0
usleep 15000

mount -t configfs none /customer/config
echo 34 > sys/class/mstar/msys/booting_time
insmod /customer/modules/4.9.227/fat.ko
insmod /customer/modules/4.9.227/vfat.ko
insmod /customer/modules/4.9.227/mmc_core.ko
insmod /customer/modules/4.9.227/mmc_block.ko
insmod /customer/modules/4.9.227/kdrv_sdmmc.ko
insmod /customer/modules/4.9.227/usb-common.ko
insmod /customer/modules/4.9.227/usbcore.ko
insmod /customer/modules/4.9.227/ehci-hcd.ko
insmod /customer/modules/4.9.227/usb-storage.ko
insmod /customer/modules/4.9.227/nls_utf8.ko
insmod /customer/modules/4.9.227/ntfs.ko

# === Thingino-Style Auto-Update (MicroSD & USB-Stick) ===
mkdir -p /mnt/mmc /mnt/usb
sleep 1
mount -t vfat /dev/mmcblk0p1 /mnt/mmc 2>/dev/null || mount -t vfat /dev/mmcblk0 /mnt/mmc 2>/dev/null
for pkg in /mnt/mmc/openscopeos-update.tar.gz /mnt/mmc/scopeos-update.tar.gz /mnt/mmc/yizhan-update.tar.gz; do
\tif [ -f "$pkg" ]; then
\t\techo "[AUTO-UPDATE] MicroSD $pkg gefunden!"
\t\t/bootconfig/bin/sysupgrade "$pkg"
\tfi
done
if [ -b /dev/sda1 ] || [ -b /dev/sda ]; then
\tmount -t vfat /dev/sda1 /mnt/usb 2>/dev/null || mount -t vfat /dev/sda /mnt/usb 2>/dev/null
\tfor pkg in /mnt/usb/openscopeos-update.tar.gz /mnt/usb/scopeos-update.tar.gz /mnt/usb/yizhan-update.tar.gz; do
\t\tif [ -f "$pkg" ]; then
\t\t\techo "[AUTO-UPDATE] USB $pkg gefunden!"
\t\t\t/bootconfig/bin/sysupgrade "$pkg"
\t\tfi
\tdone
\tumount /mnt/usb 2>/dev/null
fi

# === Optionaler SD-Override (/mnt/mmc/custom/boot.sh) ===
if [ -f /mnt/mmc/custom/boot.sh ]; then
\techo "[CUSTOM] Starte /mnt/mmc/custom/boot.sh ..."
\t/bin/sh /mnt/mmc/custom/boot.sh &
else
\t# === Eingebaute deutsche Firmware (laeuft komplett ohne SD-Karte) ===
\tif [ -f /bootconfig/custom/zh_CN.json ]; then
\t\tmount --bind /bootconfig/custom/zh_CN.json /customer/UI/res/lang/zh_CN.json
\tfi
\tnvconf set 0 Camera.Menu.Language German 2>/dev/null

\tif [ -f /customer/usb_net_mode ]; then
\t\techo "[YIZHAN] USB-Netzwerk-Modus aktiv (192.168.10.1)..."
\t\tpasswd -d root 2>/dev/null
\t\tinsmod /customer/modules/4.9.227/udc-core.ko
\t\tinsmod /customer/modules/4.9.227/libcomposite.ko
\t\tinsmod /customer/wifi/u_ether.ko
\t\tinsmod /customer/wifi/usb_f_rndis.ko
\t\tinsmod /customer/modules/4.9.227/udc-msb250x.ko
\t\tG=/customer/config/usb_gadget/g_rndis
\t\tmkdir -p $G/strings/0x409 $G/functions/rndis.usb0 $G/configs/c.1/strings/0x409
\t\techo 0x1d6b > $G/idVendor
\t\techo 0x0104 > $G/idProduct
\t\techo 0x0100 > $G/bcdDevice
\t\techo 0x0200 > $G/bcdUSB
\t\techo 0xEF > $G/bDeviceClass
\t\techo 0x02 > $G/bDeviceSubClass
\t\techo 0x01 > $G/bDeviceProtocol
\t\techo 1 > $G/os_desc/use
\t\techo 0xcd > $G/os_desc/b_vendor_code
\t\techo MSFT100 > $G/os_desc/qw_sign
\t\techo "OPENSCOPEOS4K" > $G/strings/0x409/serialnumber
\t\techo "OpenScopeOS" > $G/strings/0x409/manufacturer
\t\techo "OpenScopeOS-4K-RNDIS" > $G/strings/0x409/product
\t\techo RNDIS > $G/functions/rndis.usb0/os_desc/interface.rndis/compatible_id
\t\techo 5162001 > $G/functions/rndis.usb0/os_desc/interface.rndis/sub_compatible_id
\t\techo "RNDIS" > $G/configs/c.1/strings/0x409/configuration
\t\tln -s $G/functions/rndis.usb0 $G/configs/c.1/
\t\tln -s $G/configs/c.1 $G/os_desc/
\t\tUDC=`ls /sys/class/udc | head -n 1`
\t\techo "$UDC" > $G/UDC
\t\tifconfig usb0 192.168.10.1 netmask 255.255.255.0 up
\t\tbusybox tcpsvd -vE 0.0.0.0 21 busybox ftpd -w / &
\t\tmkdir -p /mnt/mmc/DCIM 2>/dev/null
\t\tln -sfn /mnt/mmc/DCIM /bootconfig/custom/www/dcim 2>/dev/null
\t\tbusybox httpd -p 80 -h /bootconfig/custom/www &
\t\tENGINE_ARGS="--no-uvc"
\telif ls /dev/bus/usb/*/* 2>/dev/null | grep -vq '/001$'; then
\t\techo "[YIZHAN] USB-Host-Geraet erkannt (Maus/Tastatur) -> ueberspringe UDC/Webcam"
\t\tENGINE_ARGS="--no-uvc"
\telse
\t\tinsmod /customer/modules/4.9.227/cfg80211.ko
\t\tinsmod /customer/modules/4.9.227/videobuf2-core.ko
\t\tinsmod /customer/modules/4.9.227/videobuf2-v4l2.ko
\t\tinsmod /customer/modules/4.9.227/videobuf2-memops.ko
\t\tinsmod /customer/modules/4.9.227/videobuf2-vmalloc.ko
\t\tinsmod /customer/modules/4.9.227/udc-core.ko
\t\tinsmod /customer/modules/4.9.227/libcomposite.ko
\t\tinsmod /customer/modules/4.9.227/usb_f_uvc.ko
\t\tinsmod /customer/modules/4.9.227/udc-msb250x.ko
\t\tinsmod /customer/modules/4.9.227/g_webcam.ko streaming_maxpacket=3072 uac_function_enable=0
\t\tENGINE_ARGS=""
\tfi

\tmkdir -p /mnt/mmc/DCIM 2>/dev/null
\tif [ -x /bootconfig/bin/yizhan_engine ]; then
\t\tLD_LIBRARY_PATH=/lib:/customer/UI/lib:/customer/wifi/lib /bootconfig/bin/yizhan_engine $ENGINE_ARGS </dev/null >/tmp/yizhan_engine.log 2>&1 &
\tfi
fi
"""


def write_cpio_entry(out: io.BytesIO, ino: int, mode: int, name: str, data: bytes | None) -> None:
    name_bytes = name.encode("ascii")
    namesize = len(name_bytes) + 1
    filesize = len(data) if data else 0
    nlink = 2 if (mode & 0xF000) == 0x4000 else 1
    hdr = (
        f"070701{ino:08x}{mode:08x}0000000000000000{nlink:08x}00000000"
        f"{filesize:08x}00000000000000000000000000000000{namesize:08x}00000000"
    ).encode("ascii")
    out.write(hdr)
    out.write(name_bytes)
    out.write(b"\x00")
    name_pad = (4 - ((110 + namesize) % 4)) % 4
    if name_pad:
        out.write(b"\x00" * name_pad)
    if filesize > 0 and data is not None:
        out.write(data)
        data_pad = (4 - (filesize % 4)) % 4
        if data_pad:
            out.write(b"\x00" * data_pad)


def main() -> None:
    if len(sys.argv) != 4:
        print("Usage: pack_firmware.py <base_rootfs.cpio.gz> <custom_dir> <out_tar_gz>", file=sys.stderr)
        sys.exit(1)

    base_gz_path, custom_dir, out_tar_gz = sys.argv[1:4]
    with gzip.open(base_gz_path, "rb") as f:
        cpio = f.read()

    demo_bytes = DEMO_SH.replace("\r\n", "\n").encode("utf-8")
    out = io.BytesIO()
    pos = 0
    replaced = False

    while pos + 110 <= len(cpio):
        magic = cpio[pos : pos + 6]
        if magic != b"070701":
            raise ValueError(f"Bad cpio magic at {pos}: {magic!r}")
        filesize = int(cpio[pos + 54 : pos + 62], 16)
        namesize = int(cpio[pos + 94 : pos + 102], 16)
        name_start = pos + 110
        name = cpio[name_start : name_start + namesize - 1].decode("ascii", errors="replace")
        data_start = (name_start + namesize + 3) & ~3
        next_pos = (data_start + filesize + 3) & ~3

        if name == "TRAILER!!!":
            ino = 0x9000
            for dname in ("bootconfig/custom", "bootconfig/custom/www", "bootconfig/custom/www/cgi-bin"):
                write_cpio_entry(out, ino, 0x41ED, dname, None)
                ino += 1

            files_to_add = [
                ("bootconfig/bin/yizhan_engine", 0x81ED, os.path.join(custom_dir, "yizhan_engine"), False),
                ("bootconfig/bin/yizhan_app", 0x81ED, os.path.join(custom_dir, "yizhan_app"), False),
                ("bootconfig/bin/yizhan_flash", 0x81ED, os.path.join(custom_dir, "yizhan_flash"), False),
                ("bootconfig/bin/sysupgrade", 0x81ED, os.path.join(custom_dir, "sysupgrade"), True),
                ("bootconfig/custom/zh_CN.json", 0x81A4, os.path.join(custom_dir, "zh_CN.json"), True),
                ("bootconfig/custom/default.ini", 0x81A4, os.path.join(custom_dir, "default.ini"), True),
                ("bootconfig/custom/www/index.html", 0x81A4, os.path.join(custom_dir, "www", "index.html"), True),
                ("bootconfig/custom/www/cgi-bin/api.sh", 0x81ED, os.path.join(custom_dir, "www", "cgi-bin", "api.sh"), True),
            ]
            for cname, mode, fpath, lf in files_to_add:
                with open(fpath, "rb") as fh:
                    raw = fh.read()
                if lf:
                    raw = raw.replace(b"\r\n", b"\n")
                write_cpio_entry(out, ino, mode, cname, raw)
                ino += 1
                print(f"Injected {cname} ({len(raw)} B)")

            write_cpio_entry(out, 0, 0, "TRAILER!!!", None)
            pad512 = (512 - (out.tell() % 512)) % 512
            if pad512:
                out.write(b"\x00" * pad512)
            break

        if name == "bootconfig/bin/cardv":
            print("Skipped bootconfig/bin/cardv (replaced by yizhan_engine)")
            pos = next_pos
            continue

        if name == "bootconfig/demo.sh":
            hdr = bytearray(cpio[pos : pos + 110])
            hdr[54:62] = f"{len(demo_bytes):08x}".encode("ascii")
            out.write(hdr)
            out.write(cpio[name_start:data_start])
            out.write(demo_bytes)
            pad = (4 - (len(demo_bytes) % 4)) % 4
            if pad:
                out.write(b"\x00" * pad)
            replaced = True
            print(f"Replaced bootconfig/demo.sh ({len(demo_bytes)} B)")
        else:
            out.write(cpio[pos:next_pos])

        pos = next_pos

    if not replaced:
        raise RuntimeError("bootconfig/demo.sh not found in base CPIO!")

    new_cpio = out.getvalue()
    gz_buf = io.BytesIO()
    with gzip.GzipFile(fileobj=gz_buf, mode="wb", compresslevel=9, mtime=0) as gz:
        gz.write(new_cpio)
    new_gz = gz_buf.getvalue()
    print(f"New rootfs.cpio.gz: {len(new_gz)} bytes (max 7340032)")
    if len(new_gz) > 0x700000:
        raise RuntimeError(f"rootfs.cpio.gz exceeds 0x700000 ({len(new_gz)} bytes)")

    sha256_bytes = f"{hashlib.sha256(new_gz).hexdigest()}  rootfs.cpio.gz\n".encode("ascii")
    md5_bytes = f"{hashlib.md5(new_gz).hexdigest()}  rootfs.cpio.gz\n".encode("ascii")

    with tarfile.open(out_tar_gz, "w:gz") as tf:
        for arcname, payload in (
            ("rootfs.cpio.gz", new_gz),
            ("rootfs.cpio.gz.sha256", sha256_bytes),
            ("rootfs.cpio.gz.md5", md5_bytes),
        ):
            ti = tarfile.TarInfo(name=arcname)
            ti.size = len(payload)
            ti.mode = 0o644
            tf.addfile(ti, io.BytesIO(payload))

    print(f"Created {out_tar_gz} ({os.path.getsize(out_tar_gz)} B)")


if __name__ == "__main__":
    main()
