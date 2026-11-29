#ifndef KIMDECK_MAINTENANCE_H
#define KIMDECK_MAINTENANCE_H

#define MAINT_LOG_SIZE 4096
#define MAINT_LOG_COLS 56
#define MAINT_LOG_ROWS 10

static int maintenance_page=0;

static char maintenance_log[MAINT_LOG_SIZE+1];
static unsigned short maintenance_lines[MAINT_LOG_SIZE];

static int maintenance_log_size=0;
static int maintenance_line_count=0;
static int maintenance_offset=0;
static int maintenance_log_error=0;
static int maintenance_log_tail=0;

/* Check whether a system file can be opened */

static int maintenance_readable(const char *path)
{
    int fd=call3(5,(int)path,0,0);

    if(fd<0)
        return 0;

    call3(6,fd,0,0);

    return 1;
}


#define MAINT_BACKUP \
    "/tmp/sdcard/KimDeck/backups/kimdeck.manual"

#define MAINT_BACKUP_TEMP \
    "/tmp/sdcard/KimDeck/backups/kimdeck.manual.new"

static unsigned char maintenance_copy_buffer[4096];
static unsigned char maintenance_verify_buffer[4096];

static int maintenance_action_status=0;

/* Read a complete chunk or stop at EOF */


static const char *maintenance_backup_stage="Unknown";
static int maintenance_backup_errno=0;

/* Read a chunk while preserving Linux error codes */

static int maintenance_read_chunk(
    int fd,unsigned char *buf,int size)
{
    int total=0;

    while(total<size){

        int n=call3(
            3,fd,(int)(buf+total),size-total);

        if(n==-4)
            continue;

        if(n<0)
            return n;

        if(n==0)
            break;

        total+=n;
    }

    return total;
}

/* Back up the running executable with diagnostics */

static int maintenance_backup_running(void)
{
    int src=-1;
    int dst=-1;
    int result=-1;
    int created=0;
    int total=0;
    int rc=0;

    maintenance_backup_errno=0;

    maintenance_backup_stage="Open /proc/self/exe";

    src=call3(5,(int)"/proc/self/exe",0,0);

    if(src<0){
        rc=src;
        goto done;
    }

    maintenance_backup_stage="Create temporary backup";

    dst=call3(
        5,(int)MAINT_BACKUP_TEMP,0xc1,0644);

    if(dst<0){
        rc=dst;
        goto done;
    }

    created=1;

    for(;;){

        maintenance_backup_stage="Read running executable";

        int n=maintenance_read_chunk(
            src,maintenance_copy_buffer,4096);

        if(n<0){
            rc=n;
            goto done;
        }

        if(n==0)
            break;

        total+=n;

        maintenance_backup_stage="Check executable size";

        if(total>4194304)
            goto done;

        int written=0;

        maintenance_backup_stage="Write temporary backup";

        while(written<n){

            int w=call3(
                4,dst,
                (int)(maintenance_copy_buffer+written),
                n-written);

            if(w==-4)
                continue;

            if(w<=0){
                rc=w;
                goto done;
            }

            written+=w;
        }
    }

    maintenance_backup_stage="Check backup size";

    if(total==0)
        goto done;

    maintenance_backup_stage="Flush backup to SD";

    rc=storage_sync(dst);

    if(rc<0)
        goto done;

    maintenance_backup_stage="Close temporary backup";

    rc=call3(6,dst,0,0);
    dst=-1;

    if(rc<0)
        goto done;

    maintenance_backup_stage="Close source executable";

    rc=call3(6,src,0,0);
    src=-1;

    if(rc<0)
        goto done;

    maintenance_backup_stage="Reopen source executable";

    src=call3(5,(int)"/proc/self/exe",0,0);

    if(src<0){
        rc=src;
        goto done;
    }

    maintenance_backup_stage="Reopen temporary backup";

    dst=call3(
        5,(int)MAINT_BACKUP_TEMP,0,0);

    if(dst<0){
        rc=dst;
        goto done;
    }

    int verified=0;

    for(;;){

        maintenance_backup_stage="Read source for verification";

        int a=maintenance_read_chunk(
            src,maintenance_copy_buffer,4096);

        if(a<0){
            rc=a;
            goto done;
        }

        maintenance_backup_stage="Read backup for verification";

        int b=maintenance_read_chunk(
            dst,maintenance_verify_buffer,4096);

        if(b<0){
            rc=b;
            goto done;
        }

        maintenance_backup_stage="Compare backup contents";

        rc=0;

        if(a!=b){

            char num[12];

            logmsg("Verification length mismatch at byte ");
            settings_number(verified,num);
            logmsg(num);

            logmsg(" | Source chunk: ");
            settings_number(a,num);
            logmsg(num);

            logmsg(" | Backup chunk: ");
            settings_number(b,num);
            logmsg(num);
            logmsg("\n");

            goto done;
        }

        if(a==0)
            break;

        for(int i=0;i<a;i++){

            if(maintenance_copy_buffer[i]!=
               maintenance_verify_buffer[i]){

                char num[12];

                logmsg("Verification content mismatch at byte ");
                settings_number(verified+i,num);
                logmsg(num);
                logmsg("\n");

                goto done;
            }
        }

        verified+=a;
    }

    maintenance_backup_stage="Verify total byte count";

    if(verified!=total)
        goto done;

    maintenance_backup_stage="Close verified backup";

    rc=call3(6,dst,0,0);
    dst=-1;

    if(rc<0)
        goto done;

    maintenance_backup_stage="Install verified backup";

    rc=storage_rename(
        MAINT_BACKUP_TEMP,MAINT_BACKUP);

    if(rc<0)
        goto done;

    created=0;

    asm volatile("swi 0x900024"
        :
        :
        : "r0","memory","cc");

    result=0;

done:

    if(src>=0)
        call3(6,src,0,0);

    if(dst>=0)
        call3(6,dst,0,0);

    if(created)
        storage_unlink(MAINT_BACKUP_TEMP);

    if(result<0){

        maintenance_backup_errno=
            rc<0?-rc:0;

        char num[12];

        settings_number(
            maintenance_backup_errno,num);

        logmsg("Backup failed: ");
        logmsg(maintenance_backup_stage);
        logmsg(" | errno=");
        logmsg(num);
        logmsg("\n");

    } else {

        logmsg("Manual backup verified\n");
    }

    return result;
}

/* Maintenance menu */

static void maintenance_main(void)
{
    settings_header("KIMDECK | Maintenance");

    const char *labels[6]={
        "Diagnostics","Boot Log",
        "Backup System","Rollback System",
        "Reset Settings","Safe SD Unmount"
    };

    for(int i=0;i<6;i++){

        int x=12+(i%2)*234;
        int y=52+(i/2)*60;

        settings_button(
            x,y,222,48,labels[i]);
    }

    draw_text(112,240,
        "Maintenance tools ready",KD_MUTED);
}

/* Diagnostic result */

static void maintenance_result(
    int y,const char *label,int passed)
{
    draw_text(12,y,label,KD_TEXT);

    draw_text(336,y,
        passed?"OK":"CHECK",
        passed?KD_ACCENT:KD_WARNING);
}

/* Read-only system diagnostics */

static void maintenance_diagnostics(void)
{
    settings_header("KIMDECK | Diagnostics");

    int total,used,available;

    maintenance_result(52,
        "SD filesystem",
        storage_capacity(
            &total,&used,&available)==0);

    maintenance_result(76,
        "Main executable readable",
        maintenance_readable(
            "/tmp/sdcard/KimDeck/system/kimdeck"));

    maintenance_result(100,
        "Fallback readable",
        maintenance_readable(
            "/tmp/sdcard/KimDeck/system/kimdeck.previous"));

    maintenance_result(124,
        "Supervisor readable",
        maintenance_readable(
            "/tmp/sdcard/KimDeck/system/supervisor.sh"));

    maintenance_result(148,
        "Boot hook readable",
        maintenance_readable(
            "/tmp/sdcard/A254/c0pyme"));

    maintenance_result(172,
        "Boot log readable",
        maintenance_readable(
            "/tmp/sdcard/KimDeck/system/boot.log"));

    maintenance_result(196,
        "Brightness within limits",
        hw_brightness>=HW_MIN_BRIGHTNESS &&
        hw_brightness<=hw_max_brightness);

    settings_button(
        12,232,456,30,"REFRESH");
}

/* Read the most recent 4 KiB of boot log */

static void maintenance_load_log(void)
{
    maintenance_log_size=0;
    maintenance_line_count=0;
    maintenance_offset=0;
    maintenance_log_error=0;
    maintenance_log_tail=0;

    int fd=call3(5,
        (int)"/tmp/sdcard/KimDeck/system/boot.log",
        0,0);

    if(fd<0){
        maintenance_log_error=1;
        return;
    }

    /* ARM OABI lseek: SEEK_END */

    int size=call3(19,fd,0,2);

    if(size<0){
        call3(6,fd,0,0);
        maintenance_log_error=1;
        return;
    }

    int start=0;

    if(size>MAINT_LOG_SIZE){
        start=size-MAINT_LOG_SIZE;
        maintenance_log_tail=1;
    }

    /* SEEK_SET */

    if(call3(19,fd,start,0)<0){
        call3(6,fd,0,0);
        maintenance_log_error=1;
        return;
    }

    while(maintenance_log_size<MAINT_LOG_SIZE){

        int n=call3(
            3,fd,
            (int)(maintenance_log+maintenance_log_size),
            MAINT_LOG_SIZE-maintenance_log_size);

        if(n==-4)
            continue;

        if(n<0){
            maintenance_log_error=1;
            break;
        }

        if(n==0)
            break;

        maintenance_log_size+=n;
    }

    call3(6,fd,0,0);

    maintenance_log[maintenance_log_size]=0;

    if(maintenance_log_error)
        return;

    /* Index display rows and wrap long lines */

    int pos=0;

    while(pos<maintenance_log_size){

        maintenance_lines[
            maintenance_line_count++]=pos;

        int col=0;

        while(pos<maintenance_log_size &&
              maintenance_log[pos]!='\n' &&
              col<MAINT_LOG_COLS){

            pos++;
            col++;
        }

        if(pos<maintenance_log_size &&
           maintenance_log[pos]=='\n')
            pos++;
    }

    /* Open at the newest log entries */

    if(maintenance_line_count>MAINT_LOG_ROWS)
        maintenance_offset=
            maintenance_line_count-MAINT_LOG_ROWS;
}

/* Boot log viewer */

static void maintenance_log_draw(void)
{
    settings_header("KIMDECK | Boot Log");

    draw_text(12,43,
        maintenance_log_tail?
        "Recent log - last 4 KiB":
        "Current boot session",
        KD_MUTED);

    rect(8,62,464,166,KD_INSET);

    if(maintenance_log_error){

        draw_text(16,72,
            "Unable to read boot log",
            KD_ERROR);

    } else if(!maintenance_line_count){

        draw_text(16,72,
            "Boot log is empty",
            KD_MUTED);

    } else {

        for(int row=0;row<MAINT_LOG_ROWS;row++){

            int index=maintenance_offset+row;

            if(index>=maintenance_line_count)
                break;

            int pos=maintenance_lines[index];
            char line[MAINT_LOG_COLS+1];

            int col=0;

            while(pos<maintenance_log_size &&
                  maintenance_log[pos]!='\n' &&
                  col<MAINT_LOG_COLS){

                unsigned char c=maintenance_log[pos++];

                if(c=='\r' || c=='\t')
                    c=' ';

                if(c<32 || c>126)
                    c='?';

                line[col++]=c;
            }

            line[col]=0;

            draw_text(16,64+row*16,
                line,KD_TEXT);
        }
    }

    settings_button(12,232,144,30,"UP");
    settings_button(168,232,144,30,"DOWN");
    settings_button(324,232,144,30,"REFRESH");
}


/* Backup and preference reset confirmation */

static void maintenance_action_draw(void)
{
    int backup=maintenance_page==3;

    settings_header(
        backup?
        "KIMDECK | Backup System":
        "KIMDECK | Reset Settings");

    if(maintenance_action_status==1){

        draw_text(12,65,
            backup?"Backup successful":
                   "Settings restored",
            KD_ACCENT);

        draw_text(12,95,
            backup?"Executable verified byte for byte":
                   "Brightness restored to LOW",
            KD_TEXT);

        draw_text(12,119,
            "Personal data preserved",
            KD_MUTED);

        settings_button(
            12,174,456,45,"DONE");

        return;
    }

    if(maintenance_action_status<0){

        draw_text(12,65,
            backup?"Backup failed":"Reset failed",
            KD_ERROR);

        if(backup){

            char num[12];

            settings_number(
                maintenance_backup_errno,num);

            draw_text(12,95,
                "Failed operation:",KD_MUTED);

            draw_text(12,119,
                maintenance_backup_stage,
                KD_TEXT);

            draw_text(12,143,
                "Linux errno:",KD_MUTED);

            draw_text(120,143,
                num,KD_ERROR);

        } else {

            draw_text(12,95,
                "Check brightness and storage",
                KD_MUTED);
        }

        settings_button(
            12,174,456,45,"BACK");

        return;
    }

    draw_text(12,65,
        backup?"Back up running KimDeck?":
               "Restore default preferences?",
        KD_ACCENT);

    draw_text(12,93,
        backup?"Replaces existing manual backup.":
               "Screen brightness: LOW",
        KD_TEXT);

    draw_text(12,117,
        backup?"Automatic fallback is preserved.":
               "Personal data will be preserved.",
        KD_MUTED);

    settings_button(
        12,174,222,45,"CANCEL");

    rect(246,174,222,45,
        backup?KD_NAV:KD_DANGER);

    outline(246,174,222,45,KD_CONTROL_BORDER);

    draw_text(
        backup?333:337,188,
        backup?"BACKUP":"RESET",
        KD_WHITE);
}

#include "rollback.h"

/* Draw selected maintenance screen */

static void maintenance_removal_draw(void)
{
    settings_header("KIMDECK | Safe SD Unmount");

    draw_text(12,65,
        "Prepare SD card for removal?",
        KD_WARNING);

    draw_text(12,95,
        "KimDeck will close and flush data.",
        KD_TEXT);

    draw_text(12,119,
        "Both SD mounts will be released.",
        KD_TEXT);

    draw_text(12,143,
        "Shutdown required before removal.",
        KD_WARNING);

    rect(12,230,222,34,KD_NAV);
    outline(12,230,222,34,KD_ACCENT);

    draw_text(63,239,
        "CONFIRM UNMOUNT",KD_WHITE);

    settings_button(
        246,230,222,34,"CANCEL");
}

static void maintenance_draw(void)
{
    if(maintenance_page==8){

        maintenance_removal_draw();
        return;
    }

    if(maintenance_page==1)
        maintenance_diagnostics();

    else if(maintenance_page==2)
        maintenance_log_draw();

    else if(maintenance_page==3 ||
            maintenance_page==4)
        maintenance_action_draw();

    else if(maintenance_page==5)
        rollback_draw();

    else if(maintenance_page==6 ||
            maintenance_page==7)
        rollback_confirm_draw();

    else
        maintenance_main();
}

/* Maintenance touchscreen controls */

static void maintenance_touch(int x,int y)
{
    if(maintenance_page==8){

        if(y>=230 && y<264){

            if(x>=246 && x<468){

                logmsg("SD unmount cancelled\n");
                maintenance_page=0;

            } else if(x>=12 && x<234){

                logmsg("SD unmount requested\n");

                asm volatile("swi 0x900024"
                    :
                    :
                    : "r0","memory","cc");

                process_exit(16);
            }
        }

        return;
    }

    if(maintenance_page==0){

        if(y>=52 && y<100){

            if(x>=12 && x<234)
                maintenance_page=1;

            else if(x>=246 && x<468){

                maintenance_page=2;
                maintenance_load_log();
            }

        } else if(x>=246 && x<468 &&
                  y>=112 && y<160){

            maintenance_page=5;

        } else if(x>=246 && x<468 &&
                  y>=172 && y<220){

            maintenance_page=8;
            logmsg("SD unmount confirmation opened\n");

        } else if(x>=12 && x<234){

            if(y>=112 && y<160){

                maintenance_page=3;
                maintenance_action_status=0;

            } else if(y>=172 && y<220){

                maintenance_page=4;
                maintenance_action_status=0;
            }
        }

    } else if(maintenance_page>=5 &&
              maintenance_page<=7){

        rollback_touch(x,y);

    } else if(maintenance_page==3 ||
              maintenance_page==4){

        if(y>=174 && y<219){

            if(maintenance_action_status!=0){

                if(x>=12 && x<468)
                    maintenance_page=0;

            } else if(x>=12 && x<234){

                maintenance_page=0;

            } else if(x>=246 && x<468){

                int result;

                if(maintenance_page==3){

                    result=maintenance_backup_running();

                } else {

                    result=hw_set_brightness(
                        HW_MIN_BRIGHTNESS);

                    if(result==0)
                        settings_error=0;
                }

                maintenance_action_status=
                    result==0?1:-1;
            }
        }

    } else if(maintenance_page==2){

        if(y>=232 && y<262){

            if(x>=12 && x<156){

                maintenance_offset-=MAINT_LOG_ROWS;

                if(maintenance_offset<0)
                    maintenance_offset=0;

            } else if(x>=168 && x<312){

                int limit=
                    maintenance_line_count-MAINT_LOG_ROWS;

                if(limit<0)
                    limit=0;

                maintenance_offset+=MAINT_LOG_ROWS;

                if(maintenance_offset>limit)
                    maintenance_offset=limit;

            } else if(x>=324 && x<468){

                maintenance_load_log();
            }
        }
    }

    /* Settings refreshes hardware and redraws */
}

#endif
