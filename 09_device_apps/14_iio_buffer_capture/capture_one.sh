#!/bin/sh
set -eu

raw=0
reader=
if [ "$#" -eq 1 ] && [ "$1" = '--raw' ]; then
    raw=1
    # Keep a separate descriptor for the scan bytes; send messages to stderr.
    exec 3>&1 1>&2
elif [ "$#" -eq 2 ] && [ "$1" = '--reader' ] && [ -x "$2" ]; then
    reader=$2
elif [ "$#" -ne 0 ]; then
    printf 'Usage: %s [--raw | --reader ./program]\n' "$0" >&2
    exit 2
fi

device=/sys/bus/iio/devices/iio:device1
node=/dev/iio:device1
scan=$device/scan_elements

[ -c "$node" ] && [ "$(cat "$device/name")" = icm20608 ] || {
    echo 'Expected ICM20608 at iio:device1.' >&2
    exit 1
}
[ "$(cat "$device/buffer/enable")" = 0 ] || {
    echo 'The buffer is already enabled.' >&2
    exit 1
}
for attr in "$scan"/*_en; do
    [ "$(cat "$attr")" = 0 ] || {
        printf 'A scan element is already enabled: %s\n' "$attr" >&2
        exit 1
    }
done

index=0
for axis in x y z; do
    attr=$scan/in_accel_${axis}
    [ "$(cat "${attr}_index")" = "$index" ] &&
        [ "$(cat "${attr}_type")" = 'be:s16/16>>0' ] || {
        printf 'Unexpected scan format for axis %s.\n' "$axis" >&2
        exit 1
    }
    index=$((index + 1))
done

sample=
cleanup() {
    status=$?
    trap - EXIT
    restored=1
    if printf '0\n' > "$device/buffer/enable"; then
        for axis in x y z; do
            printf '0\n' > "$scan/in_accel_${axis}_en" || restored=0
        done
    else
        restored=0
    fi
    if [ -n "$sample" ]; then
        rm -f -- "$sample" || status=1
    fi
    if [ "$restored" = 1 ]; then
        echo 'Restored initial buffer and channel settings.'
    else
        echo 'Failed to restore all IIO settings.' >&2
        status=1
    fi
    exit "$status"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

for axis in x y z; do
    printf '1\n' > "$scan/in_accel_${axis}_en"
done
printf '1\n' > "$device/buffer/enable"

if [ -n "$reader" ]; then
    timeout 8 "$reader" "$node"
    exit 0
fi

sample=$(mktemp /tmp/iio-frame.XXXXXX)
if ! timeout 3 dd if="$node" of="$sample" bs=6 count=1; then
    echo 'Could not read one IIO scan within three seconds.' >&2
    exit 1
fi
bytes=$(wc -c < "$sample")
if [ "$bytes" -ne 6 ]; then
    printf 'Expected 6 bytes, got %s.\n' "$bytes" >&2
    exit 1
fi
if [ "$raw" = 1 ]; then
    cat "$sample" >&3
else
    echo 'scan (6 bytes, X Y Z):'
    od -An -v -tx1 "$sample"
fi
