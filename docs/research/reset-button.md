# GD7200M Physical Reset Button

## Hardware findings

- SoC: STMP378X
- CPU: ARM926EJ-S
- Kernel: Linux 2.6.30
- RAM: 32 MiB
- Keyboard: stmp3xxx-keyboard
- Watchdog device: stmp3xxx_wdt
- Power device: power

## Reset button status

No dedicated reset interrupt or standard Linux
reset input device was identified.

Physical reset behavior remains unverified.

## Safety considerations

Internal writable partitions:
- /mnt/areaconfig
- /mnt/areauser
- /mnt/areatmp

Safe SD Unmount protects external SD storage
but does not unmount internal storage.

Physical reset testing is deferred until
internal firmware recovery and backup
procedures are established.

Normal shutdown and reboot remain supported.
