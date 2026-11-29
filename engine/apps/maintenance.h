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

        if(i<2){

            settings_button(
                x,y,222,48,labels[i]);

        } else {

            rect(x,y,222,48,0x192027);
            outline(x,y,222,48,0x354454);

            draw_text(
                x+(222-file_len(labels[i])*8)/2,
                y+16,labels[i],0x778899);
        }
    }

    draw_text(124,240,
        "More tools coming soon",0xaab9c8);
}

/* Diagnostic result */

static void maintenance_result(
    int y,const char *label,int passed)
{
    draw_text(12,y,label,0xdce8e4);

    draw_text(336,y,
        passed?"OK":"CHECK",
        passed?0x44e5c1:0xe7c36c);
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
        0xaab9c8);

    rect(8,62,464,166,0x192027);

    if(maintenance_log_error){

        draw_text(16,72,
            "Unable to read boot log",
            0xef5555);

    } else if(!maintenance_line_count){

        draw_text(16,72,
            "Boot log is empty",
            0xaab9c8);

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
                line,0xdce8e4);
        }
    }

    settings_button(12,232,144,30,"UP");
    settings_button(168,232,144,30,"DOWN");
    settings_button(324,232,144,30,"REFRESH");
}

/* Draw selected maintenance screen */

static void maintenance_draw(void)
{
    if(maintenance_page==1)
        maintenance_diagnostics();

    else if(maintenance_page==2)
        maintenance_log_draw();

    else
        maintenance_main();
}

/* Maintenance touchscreen controls */

static void maintenance_touch(int x,int y)
{
    if(maintenance_page==0){

        if(y>=52 && y<100){

            if(x>=12 && x<234)
                maintenance_page=1;

            else if(x>=246 && x<468){

                maintenance_page=2;
                maintenance_load_log();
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
