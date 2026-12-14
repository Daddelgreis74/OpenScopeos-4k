#!/bin/sh
# ==============================================================================
# YIZHAN-4K-ULTRA-HD - MicroSD Custom Boot Script (/mnt/mmc/custom/boot.sh)
# Wird automatisch von /bootconfig/demo.sh gestartet, wenn diese Datei existiert.
# ==============================================================================

pidof cardv >/dev/null && exit 0
pidof yizhan_engine >/dev/null && exit 0
LOG=/mnt/mmc/custom/boot.log
exec > "$LOG" 2>&1
echo "[CUSTOM] MicroSD boot.sh gestartet: $(date)"

# 1. Deutsche UI-Sprachdatei ueberlagern (kein Flash-Schreibzugriff noetig)
if [ -f /mnt/mmc/custom/zh_CN.json ]; then
	mount --bind /mnt/mmc/custom/zh_CN.json /customer/UI/res/lang/zh_CN.json
	echo "[CUSTOM] Deutsche Sprachdatei eingebunden."
fi

# 2. Sprache in nvconf auf Deutsch setzen
nvconf set 0 Camera.Menu.Language German 2>/dev/null

# 3. USB-Modus waehlen:
#    - hostmode: Reiner USB-Host-Modus (kein UDC/Webcam) fuer Maus & Tastatur
#    - devmode:  USB-RNDIS Netzwerk (192.168.10.1)
#    - sonst:    normaler USB-UVC-Webcam-Modus
if [ -f /mnt/mmc/custom/hostmode ]; then
	echo "[CUSTOM] HOSTMODE aktiv: Reiner USB-Host-Modus (kein UDC/Webcam) fuer Maus & Tastatur..."
	(sleep 6; echo "=== /dev/bus/usb ==="; ls -la /dev/bus/usb/* 2>/dev/null; echo "=== /sys/bus/usb/devices ==="; ls -la /sys/bus/usb/devices/ 2>/dev/null; echo "=== DMESG ==="; dmesg | tail -n 60) > /mnt/mmc/custom/usb_host_test.log 2>&1 &
elif [ -f /mnt/mmc/custom/devmode ]; then
	echo "[CUSTOM] DEVMODE aktiv: Lade USB-RNDIS Netzwerk via ConfigFS (192.168.10.1)..."
	passwd -d root 2>/dev/null
	insmod /customer/modules/4.9.227/udc-core.ko
	insmod /customer/modules/4.9.227/libcomposite.ko
	insmod /customer/wifi/u_ether.ko
	insmod /customer/wifi/usb_f_rndis.ko
	insmod /customer/modules/4.9.227/udc-msb250x.ko

	G=/customer/config/usb_gadget/g_rndis
	mkdir -p $G/strings/0x409 $G/functions/rndis.usb0 $G/configs/c.1/strings/0x409
	echo 0x1d6b > $G/idVendor
	echo 0x0104 > $G/idProduct
	echo 0x0100 > $G/bcdDevice
	echo 0x0200 > $G/bcdUSB
	echo 0xEF > $G/bDeviceClass
	echo 0x02 > $G/bDeviceSubClass
	echo 0x01 > $G/bDeviceProtocol
	echo 1 > $G/os_desc/use
	echo 0xcd > $G/os_desc/b_vendor_code
	echo MSFT100 > $G/os_desc/qw_sign
	echo "YIZHAN4K" > $G/strings/0x409/serialnumber
	echo "YIZHAN" > $G/strings/0x409/manufacturer
	echo "YIZHAN-4K-RNDIS" > $G/strings/0x409/product
	echo RNDIS > $G/functions/rndis.usb0/os_desc/interface.rndis/compatible_id
	echo 5162001 > $G/functions/rndis.usb0/os_desc/interface.rndis/sub_compatible_id
	echo "RNDIS" > $G/configs/c.1/strings/0x409/configuration
	ln -s $G/functions/rndis.usb0 $G/configs/c.1/
	ln -s $G/configs/c.1 $G/os_desc/
	UDC=`ls /sys/class/udc | head -n 1`
	echo "$UDC" > $G/UDC

	if ! ifconfig usb0 192.168.10.1 netmask 255.255.255.0 up; then
		echo "[CUSTOM] usb0 fehlgeschlagen, dmesg-Auszug:"
		dmesg | tail -n 15
	fi
	busybox tcpsvd -vE 0.0.0.0 21 busybox ftpd -w / &
	if [ -d /mnt/mmc/custom/www ]; then
		chmod +x /mnt/mmc/custom/www/cgi-bin/api.sh 2>/dev/null
		mkdir -p /mnt/mmc/DCIM
		ln -sfn /mnt/mmc/DCIM /mnt/mmc/custom/www/dcim
		busybox httpd -p 80 -h /mnt/mmc/custom/www &
	else
		busybox httpd -p 80 -h /customer/wifi/webserver/www &
	fi
else
	echo "[CUSTOM] Standard-Modus: Lade USB-UVC-Webcam..."
	insmod /customer/modules/4.9.227/cfg80211.ko
	insmod /customer/modules/4.9.227/videobuf2-core.ko
	insmod /customer/modules/4.9.227/videobuf2-v4l2.ko
	insmod /customer/modules/4.9.227/videobuf2-memops.ko
	insmod /customer/modules/4.9.227/videobuf2-vmalloc.ko
	insmod /customer/modules/4.9.227/udc-core.ko
	insmod /customer/modules/4.9.227/libcomposite.ko
	insmod /customer/modules/4.9.227/usb_f_uvc.ko
	insmod /customer/modules/4.9.227/udc-msb250x.ko
	insmod /customer/modules/4.9.227/g_webcam.ko streaming_maxpacket=3072 uac_function_enable=0
fi

# 3b. Native C++ Engine Test-Modus (ohne cardv!)
if [ -f /mnt/mmc/custom/native_engine ] && [ -f /mnt/mmc/custom/yizhan_engine ]; then
	mkdir -p /mnt/mmc/DCIM
	chmod +x /mnt/mmc/custom/yizhan_engine
	echo "[CUSTOM] NATIVE ENGINE aktiv (ohne cardv)!"
	LD_LIBRARY_PATH=/lib:/customer/UI/lib:/customer/wifi/lib /mnt/mmc/custom/yizhan_engine --probe > /mnt/mmc/custom/yizhan_probe.log 2>&1
	echo "[CUSTOM] Starte yizhan_engine live..."
	EXTRA_ARGS=""
	[ -f /mnt/mmc/custom/hostmode ] && EXTRA_ARGS="--no-uvc"
	LD_LIBRARY_PATH=/lib:/customer/UI/lib:/customer/wifi/lib /mnt/mmc/custom/yizhan_engine $EXTRA_ARGS </dev/null >/mnt/mmc/custom/yizhan_engine.log 2>&1 &
	(sleep 4; dmesg | tail -n 50 > /mnt/mmc/custom/dmesg.log) &
	exit 0
fi

# 4. Kamera-Anwendung mit optimierter 4K-Konfiguration starten
mkdir -p /mnt/mmc/DCIM
if [ -f /mnt/mmc/custom/default.ini ]; then
	echo "[CUSTOM] Starte cardv mit /mnt/mmc/custom/default.ini ..."
	cardv /mnt/mmc/custom/default.ini &
else
	echo "[CUSTOM] Starte cardv mit Standard-default.ini ..."
	cardv /bootconfig/bin/default.ini &
fi

# 5. Eigenes deutsches Mikroskop-OSD (yizhan_app) automatisch starten
if [ -f /mnt/mmc/custom/yizhan_app ]; then
	sleep 3
	chmod +x /mnt/mmc/custom/yizhan_app
	echo "[CUSTOM] Starte yizhan_app (Deutsches Mikroskop-OSD)..."
	LD_LIBRARY_PATH=/lib:/customer/UI/lib:/customer/wifi/lib /mnt/mmc/custom/yizhan_app </dev/null >/mnt/mmc/custom/yizhan_app.log 2>&1 &
fi
