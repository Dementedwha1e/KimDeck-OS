#ifndef KIMDECK_ROLLBACK_H
#define KIMDECK_ROLLBACK_H

#define ROLLBACK_UNDO \
    "/tmp/sdcard/KimDeck/backups/kimdeck.undo"

/* Basic compatibility check for KimDeck executables */

static int rollback_valid(const char *path)
{
    unsigned char h[52];

    int fd=call3(5,(int)path,0,0);

    if(fd<0)
        return 0;

    int n=maintenance_read_chunk(
        fd,h,sizeof(h));

    int size=call3(19,fd,0,2);

    call3(6,fd,0,0);

    if(n!=sizeof(h) ||
       size<52 || size>4194304)
        return 0;

    /* ELF magic, 32-bit, little endian, ARM OABI */

    if(h[0]!=0x7f ||
       h[1]!='E' ||
       h[2]!='L' ||
       h[3]!='F' ||
       h[4]!=1 ||
       h[5]!=1 ||
       h[6]!=1 ||
       h[7]!=0x61)
        return 0;

    /* Executable type and ARM machine */

    if(h[16]!=2 || h[17]!=0 ||
       h[18]!=40 || h[19]!=0)
        return 0;

    /* Tested legacy ARM executable flags */

    if(h[36]!=2 ||
       h[37]!=0 ||
       h[38]!=0 ||
       h[39]!=0)
        return 0;

    return 1;
}

static void rollback_button(
    int y,const char *label,int enabled)
{
    if(enabled){

        settings_button(
            12,y,456,45,label);

    } else {

        rect(12,y,456,45,KD_INSET);
        outline(12,y,456,45,0x354454);

        draw_text(
            12+(456-file_len(label)*8)/2,
            y+14,label,0x778899);
    }
}

/* Restore selection */

static void rollback_draw(void)
{
    settings_header("KIMDECK | Rollback");

    int manual=rollback_valid(MAINT_BACKUP);
    int undo=rollback_valid(ROLLBACK_UNDO);

    draw_text(12,52,
        "Manual backup",KD_TEXT);

    draw_text(340,52,
        manual?"READY":"NONE",
        manual?KD_ACCENT:0x778899);

    rollback_button(
        80,"RESTORE BACKUP",manual);

    draw_text(12,140,
        "Undo backup",KD_TEXT);

    draw_text(340,140,
        undo?"READY":"NONE",
        undo?KD_ACCENT:0x778899);

    rollback_button(
        168,"UNDO ROLLBACK",undo);

    draw_text(148,240,
        "Personal data preserved",
        KD_MUTED);
}

/* Restore confirmation */

static void rollback_confirm_draw(void)
{
    int undo=maintenance_page==7;

    settings_header("KIMDECK | Rollback");

    draw_text(12,65,
        undo?"Undo last rollback?":
             "Restore manual backup?",
        KD_ACCENT);

    draw_text(12,95,
        undo?"Restore the preserved executable.":
        recovery_active?"Existing undo will be preserved.":
             "Current executable will be preserved.",
        KD_TEXT);

    draw_text(12,119,
        "Documents and saves are untouched.",
        KD_MUTED);

    draw_text(12,143,
        "KimDeck will reload automatically.",
        KD_MUTED);

    settings_button(
        12,181,222,45,"CANCEL");

    rect(246,181,222,45,KD_DANGER);
    outline(246,181,222,45,KD_CONTROL_BORDER);

    draw_text(329,195,
        "RESTORE",KD_WHITE);
}

static void rollback_touch(int x,int y)
{
    if(maintenance_page==5){

        if(x>=12 && x<468){

            if(y>=80 && y<125 &&
               rollback_valid(MAINT_BACKUP))
                maintenance_page=6;

            else if(y>=168 && y<213 &&
                    rollback_valid(ROLLBACK_UNDO))
                maintenance_page=7;
        }

    } else if(y>=181 && y<226){

        if(x>=12 && x<234){

            maintenance_page=5;

        } else if(x>=246 && x<468){

            int undo=maintenance_page==7;

            const char *source=
                undo?ROLLBACK_UNDO:MAINT_BACKUP;

            if(!rollback_valid(source)){

                logmsg("Restore refused: invalid backup\n");
                maintenance_page=5;
                return;
            }

            asm volatile("swi 0x900024"
                :
                :
                : "r0","memory","cc");

            process_exit(undo?14:13);
        }
    }
}

#endif
