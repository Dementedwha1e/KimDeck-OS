
#include "../sdk/graphics.h"
#include "../sdk/process.h"

void _start(void)
{
    if(init_fb()<0)
        process_exit(1);

    int touch=call3(
        5,(int)"/dev/input/event0",0,0);

    if(touch<0)
        process_exit(2);

    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,
        "KIMDECK | External Demo",0x44e5c1);

    outline(20,55,440,125,0x44e5c1);

    draw_text(40,75,
        "Standalone application running!",0xffffff);

    draw_text(40,105,
        "Loaded independently from SD card.",0xaab9c8);

    draw_text(40,135,
        "KimDeck SDK test",0x44e5c1);

    rect(140,205,200,45,0x235c53);
    outline(140,205,200,45,0x44e5c1);

    draw_text(184,219,
        "EXIT TO HOME",0xffffff);

    struct input_event ev;

    int x=0,y=0,pressure=0;
    int have_x=0,have_y=0;
    int active=0;

    while(1){

        if(call3(3,touch,(int)&ev,16)!=16)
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

        if(ev.type==0 && ev.code==0){

            if(pressure>0 && !active &&
               have_x && have_y){

                int sx=
                    (-9697*x-16*y+37029368)>>16;

                int sy=
                    (-39*x-4908*y+19889754)>>16;

                if(sx>=140 && sx<340 &&
                   sy>=205 && sy<250)
                    active=2;
                else
                    active=1;
            }

            if(pressure==0){

                if(active==2)
                    break;

                active=0;
            }
        }
    }

    call3(6,touch,0,0);

    process_exit(0);
}
