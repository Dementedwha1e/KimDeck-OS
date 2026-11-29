#ifndef KIMDECK_REMOVAL_H
#define KIMDECK_REMOVAL_H

#define REMOVAL_REQUEST 16
#define REMOVAL_RETURN 17

/* Detect the independent RAM executable */

static int removal_detect(void)
{
    char path[256];

    const char expected[]=
        "/tmp/kimdeck-removal";

    register int r0 asm("r0")=
        (int)"/proc/self/exe";

    register int r1 asm("r1")=(int)path;
    register int r2 asm("r2")=sizeof(path);

    asm volatile("swi 0x900055"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    if(r0!=sizeof(expected)-1)
        return 0;

    for(int i=0;i<r0;i++){

        if(path[i]!=expected[i])
            return 0;
    }

    return 1;
}

/* Independent RAM interface */

static char removal_status(void)
{
    char status='?';

    int fd=call3(
        5,(int)"/tmp/kimdeck-removal.state",0,0);

    if(fd<0)
        return '?';

    if(call3(3,fd,(int)&status,1)!=1)
        status='?';

    call3(6,fd,0,0);

    return status;
}

static void removal_draw(void)
{
    char status=removal_status();

    int success=status=='1';

    u32 color=success?0x44e5c1:0xef5555;

    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,
        success?0x1c242e:0x302820);

    draw_text(12,11,
        success?"KIMDECK | SD UNMOUNT :)":
                "KIMDECK | SD UNMOUNT :(",
        color);

    if(success){

        draw_text(12,65,
            "SD UNMOUNT VERIFIED",color);

        draw_text(12,95,
            "Both SD mounts released.",
            0xdce8e4);

        draw_text(12,119,
            "KimDeck is running from RAM.",
            0xdce8e4);

    } else {

        draw_text(12,65,
            "SD UNMOUNT FAILED",color);

        const char *reason=
            status=='2'?"Bind mount release failed.":
            status=='3'?"Original SD mount release failed.":
            status=='4'?"Mount verification failed.":
            status=='5'?"Mount precheck failed.":
            status=='6'?"Shutdown command returned.":
                        "Unknown unmount status.";

        draw_text(12,95,reason,0xdce8e4);

        draw_text(12,119,
            "DO NOT REMOVE SD CARD.",
            0xe7c36c);
    }

    draw_text(12,155,
        "Power off before removing SD.",
        0xaab9c8);

    rect(12,202,456,48,
        success?0x235c53:0x63343b);

    outline(12,202,456,48,color);

    draw_text(208,218,
        "SHUTDOWN",0xffffff);
}

/* Standalone touchscreen loop */

static void removal_run(void)
{
    logmsg("RAM interface starting\n");

    if(init_fb()<0)
        process_exit(1);

    int touch=call3(
        5,(int)"/dev/input/event0",0,0);

    if(touch<0)
        process_exit(1);

    removal_draw();

    logmsg("RAM interface operational\n");

    struct input_event ev;

    int x=0,y=0,pressure=0;
    int have_x=0,have_y=0;

    for(;;){

        int n=call3(3,touch,(int)&ev,16);

        if(n==-4)
            continue;

        if(n!=16)
            break;

        if(ev.type==3){

            if(ev.code==0){
                x=ev.value;
                have_x=1;
            }

            if(ev.code==1){
                y=ev.value;
                have_y=1;
            }

            if(ev.code==24)
                pressure=ev.value;
        }

        if(ev.type==0 && ev.code==0 &&
           pressure>0 && have_x && have_y){

            int sx=
                (-9697*x-16*y+37029368)>>16;

            int sy=
                (-39*x-4908*y+19889754)>>16;

            if(sx>=12 && sx<468 &&
               sy>=202 && sy<250){

                call3(6,touch,0,0);

                logmsg("RAM shutdown requested\n");

                process_exit(10);
            }
        }
    }

    call3(6,touch,0,0);

    process_exit(1);
}

#endif
