
#!/bin/sh

cd /

ROOT=/tmp/sdcard/KimDeck
APP=$ROOT/system/kimdeck
PREVIOUS=$ROOT/system/kimdeck.previous
LOG=$ROOT/system/boot.log

FAILURES=0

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
                /bin/reboot
            fi

            sleep 5
            ;;

        12)
            FAILURES=0
            echo "Reload requested" >> "$LOG"
            sleep 1
            continue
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

