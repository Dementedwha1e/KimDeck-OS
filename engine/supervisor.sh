
#!/bin/sh

cd /

ROOT=/tmp/sdcard/KimDeck
APP=$ROOT/system/kimdeck
PREVIOUS=$ROOT/system/kimdeck.previous
LOG=$ROOT/system/boot.log

FAILURES=0


# Restore a verified executable after KimDeck exits.

restore_system()
{
    RESTORE_SOURCE=$1
    KEEP_UNDO=$2

    PRIMARY=$ROOT/system/kimdeck
    UNDO=$ROOT/backups/kimdeck.undo

    STAGE=$ROOT/system/kimdeck.restore.new
    UNDO_STAGE=$ROOT/backups/kimdeck.undo.new

    if ! command -v cmp >/dev/null 2>&1; then
        echo "Rollback refused: cmp unavailable" >> "$LOG"
        return 1
    fi

    if [ ! -s "$RESTORE_SOURCE" ]; then
        echo "Rollback refused: source unavailable" >> "$LOG"
        return 1
    fi

    if [ "$APP" = "$PREVIOUS" ]; then

        KEEP_UNDO=0

        echo "Recovery restore: preserving existing undo" >> "$LOG"

    elif [ "$APP" != "$PRIMARY" ] ||
         [ ! -s "$PRIMARY" ]; then

        echo "Rollback refused: primary unavailable" >> "$LOG"
        return 1
    fi

    if [ -e "$STAGE" ] || [ -e "$UNDO_STAGE" ]; then
        echo "Rollback refused: unfinished staging files" >> "$LOG"
        return 1
    fi

    if ! cp "$RESTORE_SOURCE" "$STAGE" ||
       ! cmp "$RESTORE_SOURCE" "$STAGE"; then

        rm -f "$STAGE"
        echo "Rollback failed: replacement copy" >> "$LOG"
        return 1
    fi

    if [ "$KEEP_UNDO" = 1 ]; then

        if ! cp "$PRIMARY" "$UNDO_STAGE" ||
           ! cmp "$PRIMARY" "$UNDO_STAGE"; then

            rm -f "$STAGE" "$UNDO_STAGE"
            echo "Rollback failed: undo copy" >> "$LOG"
            return 1
        fi

        sync

        if ! mv -f "$UNDO_STAGE" "$UNDO"; then

            rm -f "$STAGE" "$UNDO_STAGE"
            echo "Rollback failed: undo install" >> "$LOG"
            return 1
        fi

        sync
    fi

    sync

    if ! mv -f "$STAGE" "$PRIMARY"; then

        rm -f "$STAGE"
        echo "Rollback failed: primary install" >> "$LOG"
        return 1
    fi

    sync

    if ! cmp "$RESTORE_SOURCE" "$PRIMARY"; then

        echo "Rollback failed: installed copy mismatch" >> "$LOG"
        return 2
    fi

    echo "System restore verified" >> "$LOG"

    sync

    return 0
}

echo "KimDeck boot started" > "$LOG"

while true
do
    echo "Launching: $APP" >> "$LOG"
    sync

    "$APP" >> "$LOG" 2>&1
    RESULT=$?

    echo "Exit code: $RESULT" >> "$LOG"
    sync

    case "$RESULT" in
        10|11)
            echo "Power action requested" >> "$LOG"
            echo "Testing power sequence" >> "$LOG"
            sync

            # Temporarily leave unmount handling
            # disabled while diagnosing exit codes.

            if [ "$RESULT" = "10" ]; then
                /bin/poweroff
            else
                LCD=/sys/class/lcd/ili9322_lcd/lcd_power
                BL=/sys/class/backlight/stmp3xxx-bl/brightness
                TESTLOG=$ROOT/system/reboot-test.log

                echo "Warm reboot experiment" >> "$TESTLOG"
                cat "$LCD" "$BL" >> "$TESTLOG" 2>&1

                OLD_BL=$(cat "$BL")

                echo 0 > "$BL"
                sleep 1

                echo 4 > "$LCD"
                sleep 2

                echo "After LCD power-down:" >> "$TESTLOG"
                cat "$LCD" "$BL" >> "$TESTLOG" 2>&1

                sync
                /bin/reboot

                sleep 5

                echo 1 > "$LCD"
                echo "$OLD_BL" > "$BL"
            fi

            sleep 5
            ;;

        12)
            FAILURES=0
            echo "Reload requested" >> "$LOG"
            sleep 1
            continue
            ;;


        13|14)
            echo "System restore requested: $RESULT" >> "$LOG"

            if [ "$RESULT" = "13" ]; then

                restore_system \
                    "$ROOT/backups/kimdeck.manual" 1

                RESTORE_RESULT=$?

            else

                restore_system \
                    "$ROOT/backups/kimdeck.undo" 0

                RESTORE_RESULT=$?
            fi

            if [ "$RESTORE_RESULT" = "0" ]; then

                APP=$ROOT/system/kimdeck
                FAILURES=0

            elif [ "$RESTORE_RESULT" = "2" ]; then

                if [ -s "$PREVIOUS" ]; then

                    echo "Loading emergency fallback" >> "$LOG"
                    APP=$PREVIOUS
                    FAILURES=0

                else

                    echo "Recovery halted: no fallback" >> "$LOG"
                    sync

                    while true
                    do
                        sleep 10
                    done
                fi
            fi

            sync
            sleep 1
            continue
            ;;

        15)
            if [ "$APP" = "$PREVIOUS" ]; then

                echo "Retrying primary executable" >> "$LOG"

                APP=$ROOT/system/kimdeck
                FAILURES=0

            else

                echo "Primary retry ignored: not in fallback" >> "$LOG"
            fi

            sync
            sleep 1
            continue
            ;;

        16)
            RAM=/tmp/kimdeck-removal
            RAM_LOG=/tmp/kimdeck-removal.log
            STATE=/tmp/kimdeck-removal.state

            echo "Preparing SD unmount" >> "$LOG"

            rm -f "$RAM" "$RAM.new" "$STATE"

            if cp "$APP" "$RAM.new" &&
               cmp "$APP" "$RAM.new" &&
               chmod 700 "$RAM.new" &&
               mv "$RAM.new" "$RAM"; then

                echo "RAM executable verified" >> "$LOG"
                echo "Transferring logging to RAM" >> "$LOG"

                sync

            else

                echo "RAM preparation failed" >> "$LOG"

                FAILURES=0
                sleep 1
                continue
            fi

            # Stop accessing SD-based logs.

            cd /
            exec </dev/null >"$RAM_LOG" 2>&1

            STATUS=5

            # Confirm the exact mount layout discovered
            # during the hardware audit.

            if awk '
                {
                    split($3,d,":")
                    if(d[1]==179 && d[2]<32)
                        sd++

                    if($3=="179:1" &&
                       $5=="/tmp/sdcard")
                        bind++

                    if($3=="179:1" &&
                       $5=="/mnt/mmcdisk")
                        original++
                }
                END {
                    exit !(sd==2 &&
                           bind==1 &&
                           original==1)
                }
            ' /proc/self/mountinfo
            then

                if sync
                then

                    if /bin/umount /tmp/sdcard
                    then

                        echo "Bind mount released"

                        if /bin/umount /mnt/mmcdisk
                        then

                            echo "Original SD mount released"

                            STATUS=4

                            sleep 2

                            if awk '
                                {
                                    split($3,d,":")
                                    if(d[1]==179 &&
                                       d[2]<32)
                                        found++

                                    if($5=="/tmp/sdcard" ||
                                       $5=="/mnt/mmcdisk")
                                        found++
                                }
                                END {
                                    exit !(NR>0 &&
                                           found==0)
                                }
                            ' /proc/self/mountinfo
                            then
                                STATUS=1
                            fi

                        else
                            STATUS=3
                        fi

                    else
                        STATUS=2
                    fi
                fi
            fi

            echo "Unmount status: $STATUS"

            printf '%s' "$STATUS" > "$STATE"

            cat /proc/self/mountinfo

            # Never relaunch the SD executable after
            # attempting an actual unmount.

            while true
            do
                "$RAM"

                RAM_RESULT=$?

                echo "RAM exit: $RAM_RESULT"

                if [ "$RAM_RESULT" = 10 ]; then

                    sync
                    /bin/poweroff

                    sleep 5

                    printf '6' > "$STATE"

                else

                    sleep 2
                fi
            done
            ;;

        *)
            FAILURES=$((FAILURES+1))

            echo "Failure count: $FAILURES" >> "$LOG"

            if [ "$FAILURES" -ge 3 ]; then
                if [ "$APP" != "$PREVIOUS" ] &&
                   [ -f "$PREVIOUS" ]; then

                    echo "Loading fallback" >> "$LOG"

                    APP="$PREVIOUS"
                    FAILURES=0
                else
                    sync
                    while true
                    do
                        sleep 10
                    done
                fi
            fi
            ;;
    esac

    sync
    sleep 2
done

