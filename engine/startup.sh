#!/bin/sh

echo "Starting KimDeck OS"

cd /

mkdir -p /tmp/sdcard

if mount -o bind /mnt/mmcdisk /tmp/sdcard
then
    sleep 2

    echo 1 > /sys/class/lcd/ili9322_lcd/lcd_power

    sleep 2

    echo 20 > /sys/class/backlight/stmp3xxx-bl/brightness

    if cp /tmp/sdcard/KimDeck/system/supervisor.sh /tmp/kimdeck-supervisor.sh
    then
        exec /bin/sh /tmp/kimdeck-supervisor.sh
    fi
fi

echo "KimDeck startup failed"

while true
do
    sleep 10
done
