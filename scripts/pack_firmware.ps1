param(
    [Parameter(Mandatory=$true)][string]$ArtifactCustomDir,
    [string]$BaseCpio = "C:\Users\dadde\.gemini\antigravity\brain\bdd9cbea-ab8b-4f97-a8c2-69bf077720f4\scratch\extracted\rootfs.cpio",
    [string]$BaseFlash = "C:\Users\dadde\Downloads\YIZHAN-4K-ULTRA-HD\YIZHAN-4K-ULTRA-HD-1.bin",
    [string]$OutDir = "C:\Users\dadde\Downloads\YIZHAN-4K-ULTRA-HD"
)

$ErrorActionPreference = "Stop"
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)

# Build the new /bootconfig/demo.sh (Thingino-style SD/USB auto-updater + built-in German firmware)
$demoScript = @'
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
major=`cat /proc/devices | busybox awk "\$2==\"mi_poll\" {print \$1}"`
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
if [ -f /mnt/mmc/yizhan-update.tar.gz ]; then
	echo "[AUTO-UPDATE] MicroSD yizhan-update.tar.gz gefunden!"
	/bootconfig/bin/sysupgrade /mnt/mmc/yizhan-update.tar.gz
fi
if [ -b /dev/sda1 ] || [ -b /dev/sda ]; then
	mount -t vfat /dev/sda1 /mnt/usb 2>/dev/null || mount -t vfat /dev/sda /mnt/usb 2>/dev/null
	if [ -f /mnt/usb/yizhan-update.tar.gz ]; then
		echo "[AUTO-UPDATE] USB yizhan-update.tar.gz gefunden!"
		/bootconfig/bin/sysupgrade /mnt/usb/yizhan-update.tar.gz
	fi
	umount /mnt/usb 2>/dev/null
fi

# === Optionaler SD-Override (/mnt/mmc/custom/boot.sh) ===
if [ -f /mnt/mmc/custom/boot.sh ]; then
	echo "[CUSTOM] Starte /mnt/mmc/custom/boot.sh ..."
	/bin/sh /mnt/mmc/custom/boot.sh &
else
	# === Eingebaute deutsche Firmware (laeuft komplett ohne SD-Karte) ===
	if [ -f /bootconfig/custom/zh_CN.json ]; then
		mount --bind /bootconfig/custom/zh_CN.json /customer/UI/res/lang/zh_CN.json
	fi
	nvconf set 0 Camera.Menu.Language German 2>/dev/null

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

	if [ -f /bootconfig/custom/default.ini ]; then
		cardv /bootconfig/custom/default.ini &
	else
		cardv /bootconfig/bin/default.ini &
	fi

	if [ -x /bootconfig/bin/yizhan_app ]; then
		(sleep 3; LD_LIBRARY_PATH=/lib:/customer/UI/lib:/customer/wifi/lib /bootconfig/bin/yizhan_app </dev/null >/tmp/yizhan_app.log 2>&1) &
	fi
fi
'@
$demoBytes = $utf8NoBom.GetBytes(($demoScript -replace "`r`n", "`n"))

function Write-CpioEntry([System.IO.MemoryStream]$ms, [uint32]$ino, [uint32]$mode, [string]$name, [byte[]]$data) {
    $nameBytes = [System.Text.Encoding]::ASCII.GetBytes($name)
    $namesize = $nameBytes.Length + 1
    $filesize = if ($data) { $data.Length } else { 0 }
    $nlink = if (($mode -band 0xF000) -eq 0x4000) { 2 } else { 1 }
    $hdrStr = ("070701{0:x8}{1:x8}0000000000000000{2:x8}00000000{3:x8}00000000000000000000000000000000{4:x8}00000000" -f $ino, $mode, $nlink, $filesize, $namesize)
    $hdrBytes = [System.Text.Encoding]::ASCII.GetBytes($hdrStr)
    $ms.Write($hdrBytes, 0, 110)
    $ms.Write($nameBytes, 0, $nameBytes.Length)
    $ms.WriteByte(0)
    $namePad = (4 - ((110 + $namesize) % 4)) % 4
    for ($i = 0; $i -lt $namePad; $i++) { $ms.WriteByte(0) }
    if ($filesize -gt 0) {
        $ms.Write($data, 0, $filesize)
        $dataPad = (4 - ($filesize % 4)) % 4
        for ($i = 0; $i -lt $dataPad; $i++) { $ms.WriteByte(0) }
    }
}

$cpio = [System.IO.File]::ReadAllBytes($BaseCpio)
$msOut = New-Object System.IO.MemoryStream
$pos = 0
$replaced = $false

while ($pos + 110 -le $cpio.Length) {
    $magic = [System.Text.Encoding]::ASCII.GetString($cpio[$pos..($pos+5)])
    if ($magic -ne "070701") { throw "Bad cpio magic at $pos : $magic" }
    $filesize = [Convert]::ToUInt32([System.Text.Encoding]::ASCII.GetString($cpio[($pos+54)..($pos+61)]), 16)
    $namesize = [Convert]::ToUInt32([System.Text.Encoding]::ASCII.GetString($cpio[($pos+94)..($pos+101)]), 16)
    $nameStart = $pos + 110
    $name = [System.Text.Encoding]::ASCII.GetString($cpio[$nameStart..($nameStart + $namesize - 2)])
    $dataStart = ($nameStart + $namesize + 3) -band (-bnot 3)
    $nextPos = ($dataStart + $filesize + 3) -band (-bnot 3)

    if ($name -eq "TRAILER!!!") {
        # Inject new directories & files before TRAILER!!!
        [uint32]$ino = 0x9000
        Write-CpioEntry $msOut ($ino++) 0x41ED "bootconfig/custom" $null
        Write-CpioEntry $msOut ($ino++) 0x41ED "bootconfig/custom/www" $null
        Write-CpioEntry $msOut ($ino++) 0x41ED "bootconfig/custom/www/cgi-bin" $null

        $filesToAdd = @(
            @{ Name="bootconfig/bin/yizhan_app";   Mode=0x81ED; Path=(Join-Path $ArtifactCustomDir "yizhan_app");   Lf=$false },
            @{ Name="bootconfig/bin/yizhan_flash"; Mode=0x81ED; Path=(Join-Path $ArtifactCustomDir "yizhan_flash"); Lf=$false },
            @{ Name="bootconfig/bin/sysupgrade";   Mode=0x81ED; Path=(Join-Path $ArtifactCustomDir "sysupgrade");   Lf=$true  },
            @{ Name="bootconfig/custom/zh_CN.json";  Mode=0x81A4; Path=(Join-Path $ArtifactCustomDir "zh_CN.json");  Lf=$true  },
            @{ Name="bootconfig/custom/default.ini"; Mode=0x81A4; Path=(Join-Path $ArtifactCustomDir "default.ini"); Lf=$true  },
            @{ Name="bootconfig/custom/www/index.html"; Mode=0x81A4; Path=(Join-Path $ArtifactCustomDir "www\index.html"); Lf=$true },
            @{ Name="bootconfig/custom/www/cgi-bin/api.sh"; Mode=0x81ED; Path=(Join-Path $ArtifactCustomDir "www\cgi-bin\api.sh"); Lf=$true }
        )
        foreach ($item in $filesToAdd) {
            if ($item.Lf) {
                $txt = [System.IO.File]::ReadAllText($item.Path, [System.Text.Encoding]::UTF8) -replace "`r`n", "`n"
                $fBytes = $utf8NoBom.GetBytes($txt)
            } else {
                $fBytes = [System.IO.File]::ReadAllBytes($item.Path)
            }
            Write-CpioEntry $msOut ($ino++) $item.Mode $item.Name $fBytes
            Write-Host ("Injected {0} ({1} B)" -f $item.Name, $fBytes.Length)
        }

        # Write TRAILER!!! and pad to 512 bytes
        Write-CpioEntry $msOut 0 0 "TRAILER!!!" $null
        $pad512 = (512 - ($msOut.Length % 512)) % 512
        for ($i = 0; $i -lt $pad512; $i++) { $msOut.WriteByte(0) }
        break
    }

    if ($name -eq "bootconfig/demo.sh") {
        $hdr = New-Object byte[] 110
        [Array]::Copy($cpio, $pos, $hdr, 0, 110)
        $hexSize = [System.Text.Encoding]::ASCII.GetBytes(("{0:x8}" -f $demoBytes.Length))
        [Array]::Copy($hexSize, 0, $hdr, 54, 8)
        $msOut.Write($hdr, 0, 110)
        $msOut.Write($cpio, $nameStart, ($dataStart - $nameStart))
        $msOut.Write($demoBytes, 0, $demoBytes.Length)
        $pad = (4 - ($demoBytes.Length % 4)) % 4
        for ($i = 0; $i -lt $pad; $i++) { $msOut.WriteByte(0) }
        $replaced = $true
        Write-Host "Replaced bootconfig/demo.sh ($($demoBytes.Length) B)"
    } else {
        $msOut.Write($cpio, $pos, ($nextPos - $pos))
    }
    $pos = $nextPos
}
if (-not $replaced) { throw "bootconfig/demo.sh not found!" }

$newCpio = $msOut.ToArray()
$gzMs = New-Object System.IO.MemoryStream
$gz = New-Object System.IO.Compression.GZipStream($gzMs, [System.IO.Compression.CompressionLevel]::Optimal)
$gz.Write($newCpio, 0, $newCpio.Length)
$gz.Close()
$newGz = $gzMs.ToArray()
Write-Host ("New rootfs.cpio.gz: {0} bytes (max 7340032)" -f $newGz.Length)
if ($newGz.Length -gt 0x700000) { throw "rootfs.cpio.gz exceeds 0x700000!" }

# Create yizhan-update.tar.gz in temp work dir
$workDir = Join-Path $env:TEMP "yizhan_pkg_work"
if (Test-Path $workDir) { Remove-Item $workDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $workDir | Out-Null

$rootfsGzPath = Join-Path $workDir "rootfs.cpio.gz"
[System.IO.File]::WriteAllBytes($rootfsGzPath, $newGz)
$sha256 = (Get-FileHash $rootfsGzPath -Algorithm SHA256).Hash.ToLower()
$md5 = (Get-FileHash $rootfsGzPath -Algorithm MD5).Hash.ToLower()
[System.IO.File]::WriteAllBytes((Join-Path $workDir "rootfs.cpio.gz.sha256"), $utf8NoBom.GetBytes("$sha256  rootfs.cpio.gz`n"))
[System.IO.File]::WriteAllBytes((Join-Path $workDir "rootfs.cpio.gz.md5"), $utf8NoBom.GetBytes("$md5  rootfs.cpio.gz`n"))

$tarOut = Join-Path $OutDir "yizhan-update.tar.gz"
if (Test-Path $tarOut) { Remove-Item $tarOut -Force }
tar.exe -czf $tarOut -C $workDir rootfs.cpio.gz rootfs.cpio.gz.sha256 rootfs.cpio.gz.md5
Write-Host ("Created {0} ({1} B)" -f $tarOut, (Get-Item $tarOut).Length)

# Create complete 16 MiB SPI image
$fullBin = Join-Path $OutDir "YIZHAN-4K-FULL-v1.0.0.bin"
$flash = [System.IO.File]::ReadAllBytes($BaseFlash)
for ($i = 0x2C0000; $i -lt 0x9C0000; $i++) { $flash[$i] = 0xFF }
[Array]::Copy($newGz, 0, $flash, 0x2C0000, $newGz.Length)
[System.IO.File]::WriteAllBytes($fullBin, $flash)
$fullSha = (Get-FileHash $fullBin -Algorithm SHA256).Hash.ToLower()
Write-Host ("Created {0} ({1} B, SHA256={2})" -f $fullBin, $flash.Length, $fullSha)
