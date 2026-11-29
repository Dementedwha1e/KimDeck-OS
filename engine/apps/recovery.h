#ifndef KIMDECK_RECOVERY_H
#define KIMDECK_RECOVERY_H

#define RECOVERY_APP 11
#define RECOVERY_RETRY 15

static int recovery_view=0;

/* Identify the actual running executable */

static int recovery_detect(void)
{
    char path[256];

    const char *suffix="/kimdeck.previous";

    register int r0 asm("r0")=
        (int)"/proc/self/exe";

    register int r1 asm("r1")=(int)path;
    register int r2 asm("r2")=sizeof(path);

    /* ARM OABI readlink */

    asm volatile("swi 0x900055"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    int n=r0;
    int len=file_len(suffix);

    if(n<0){
        logmsg("Recovery detection failed\n");
        return 0;
    }

    if(n<len || n>=sizeof(path))
        return 0;

    for(int i=0;i<len;i++){

        if(path[n-len+i]!=suffix[i])
            return 0;
    }

    return 1;
}

/* Recovery main menu */

static void recovery_main(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x302820);

    draw_text(12,11,
        "KIMDECK | RECOVERY MODE :(",
        0xe7c36c);

    draw_text(12,51,
        "Primary system failed.",
        0xe7c36c);

    draw_text(12,75,
        "Emergency fallback active.",
        0xdce8e4);

    draw_text(12,99,
        "Personal data preserved.",
        0x44e5c1);

    const char *labels[6]={
        "Restore Backup","View Boot Log",
        "Continue to OS","Retry Primary",
        "Diagnostics","Shutdown"
    };

    for(int i=0;i<6;i++){

        int x=12+(i%2)*234;
        int y=130+(i/2)*45;

        if(i==0){

            int ready=rollback_valid(MAINT_BACKUP);

            rect(x,y,222,37,
                ready?0x235c53:0x192027);

            outline(x,y,222,37,0x5a6e82);

            draw_text(
                x+(222-file_len(labels[i])*8)/2,
                y+10,labels[i],
                ready?0xffffff:0x778899);

        } else {

            settings_button(
                x,y,222,37,labels[i]);
        }
    }
}

/* Recovery confirmation screens */

static void recovery_confirm_draw(void)
{
    settings_header("KIMDECK | Recovery :(");

    const char *message=
        recovery_view==3?
        "Restore manual backup?":
        recovery_view==4?
        "Retry primary executable?":
        "Shut down KimDeck?";

    draw_text(12,65,message,0xe7c36c);

    if(recovery_view==3){

        draw_text(12,95,
            "Replace the failed primary executable.",
            0xdce8e4);

        draw_text(12,119,
            "Existing undo backup is preserved.",
            0x44e5c1);

    } else if(recovery_view==4){

        draw_text(12,95,
            "Retry the normal boot process.",
            0xdce8e4);

        draw_text(12,119,
            "Fallback remains available.",
            0x44e5c1);

    } else {

        draw_text(12,95,
            "Saved data will be flushed.",
            0xdce8e4);
    }

    settings_button(
        12,174,222,45,"CANCEL");

    settings_button(
        246,174,222,45,"CONFIRM");
}

static void recovery_draw(void)
{
    if(recovery_view==1)
        maintenance_log_draw();

    else if(recovery_view==2)
        maintenance_diagnostics();

    else if(recovery_view>=3)
        recovery_confirm_draw();

    else
        recovery_main();
}

static void recovery_open(void)
{
    current_app=RECOVERY_APP;
    recovery_view=0;

    settings_page=5;
    maintenance_page=0;

    recovery_draw();
}

static void recovery_back(void)
{
    recovery_view=0;
    maintenance_page=0;

    recovery_draw();
}

/* Recovery touchscreen controls */

static void recovery_touch(int x,int y)
{
    if(recovery_view!=0 &&
       x>=390 && x<470 &&
       y>=5 && y<33){

        recovery_back();
        return;
    }

    if(recovery_view==1){

        maintenance_touch(x,y);
        recovery_draw();
        return;
    }

    if(recovery_view==2){

        if(y>=232 && y<262)
            hw_refresh();

        recovery_draw();
        return;
    }

    if(recovery_view>=3){

        if(y>=174 && y<219){

            if(x>=12 && x<234){

                recovery_back();

            } else if(x>=246 && x<468){

                if(recovery_view==3){

                    if(!rollback_valid(MAINT_BACKUP)){
                        recovery_back();
                        return;
                    }

                    logmsg("Recovery restore requested\n");
                    process_exit(13);

                } else if(recovery_view==4){

                    logmsg("Primary retry requested\n");
                    process_exit(RECOVERY_RETRY);

                } else {

                    power_execute(POWER_SHUTDOWN);
                }
            }
        }

        return;
    }

    for(int i=0;i<6;i++){

        int bx=12+(i%2)*234;
        int by=130+(i/2)*45;

        if(x<bx || x>=bx+222 ||
           y<by || y>=by+37)
            continue;

        switch(i){

            case 0:

                if(rollback_valid(MAINT_BACKUP))
                    recovery_view=3;

                break;

            case 1:

                recovery_view=1;
                maintenance_page=2;
                maintenance_load_log();
                break;

            case 2:

                current_app=-1;
                settings_page=0;
                maintenance_page=0;
                recovery_view=0;

                draw_menu(0);

                logmsg("Continuing in fallback OS\n");
                return;

            case 3:

                recovery_view=4;
                break;

            case 4:

                recovery_view=2;
                maintenance_page=1;
                hw_refresh();
                break;

            case 5:

                recovery_view=5;
                break;
        }

        recovery_draw();
        return;
    }
}

#endif
