#!/bin/sh
printf 'HTTP/1.0 200 OK\r\nContent-Type: application/json\r\n\r\n'

urldecode() {
	printf '%b' "$(echo "$1" | sed 's/+/ /g; s/%\([0-9A-Fa-f][0-9A-Fa-f]\)/\\x\1/g')"
}

CMD=""
ARG=""
IFS='&'
for pair in $QUERY_STRING; do
	k="${pair%%=*}"
	v="${pair#*=}"
	case "$k" in
		cmd) CMD="$(urldecode "$v")" ;;
		arg) ARG="$(urldecode "$v")" ;;
	esac
done
unset IFS

if [ "$CMD" = "status" ]; then
	MEM_FREE=$(awk '/MemFree:/ {print $2}' /proc/meminfo 2>/dev/null)
	SD_FREE=$(df -h /mnt/mmc 2>/dev/null | awk 'NR==2 {print $4}')
	PROCS=""
	pidof cardv >/dev/null 2>&1 && PROCS="cardv"
	pidof yizhan_app >/dev/null 2>&1 && PROCS="$PROCS yizhan_app"
	FILES=""
	if [ -d /mnt/mmc/DCIM ]; then
		for f in $(ls -1t /mnt/mmc/DCIM 2>/dev/null | head -n 30); do
			[ -n "$FILES" ] && FILES="$FILES,"
			FILES="$FILES\"$f\""
		done
	fi
	printf '{"ok":true,"mem_free_kb":%s,"sd_free":"%s","procs":"%s","files":[%s]}\n' \
		"${MEM_FREE:-0}" "${SD_FREE:-?}" "$PROCS" "$FILES"
	exit 0
fi

if [ "$CMD" = "fifo" ]; then
	OK=0
	case "$ARG" in
		"capture"|"rec 0"|"rec 1"|"onepushawb"|"wb 0"|"3a 0"|"3a 1"|"flicker 50"|"flicker 60"|"BlackWhite 0"|"BlackWhite 1"|"NegativeFile 0"|"NegativeFile 1"|"Mirror 0"|"Mirror 1"|"Flip 0"|"Flip 1")
			OK=1 ;;
		testfreeze\ [0-3]|zoom\ [0-3]|Noise\ [0-3])
			OK=1 ;;
		ev\ -*[0-6]|ev\ [0-6])
			OK=1 ;;
		bri\ [0-9]*|con\ [0-9]*|sat\ [0-9]*|sha\ [0-9]*)
			OK=1 ;;
	esac
	if [ "$OK" = "1" ] && [ -p /tmp/cardv_fifo ]; then
		echo "$ARG" > /tmp/cardv_fifo
		printf '{"ok":true,"sent":"%s"}\n' "$ARG"
	else
		printf '{"ok":false,"error":"invalid_or_no_fifo"}\n'
	fi
	exit 0
fi

echo '{"ok":false,"error":"unknown_cmd"}'
