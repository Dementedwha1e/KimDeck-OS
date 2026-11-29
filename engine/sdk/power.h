
#ifndef KIMDECK_POWER_H
#define KIMDECK_POWER_H

#define POWER_SHUTDOWN 10
#define POWER_REBOOT   11
#define POWER_RELOAD   12

static int power_pending=0;

static void power_execute(int action)
{
    if(action<10 || action>12)
        return;

    /* Flush filesystem writes */

    asm volatile(
    "swi 0x900024"
    :
    :
    : "r0","memory","cc"
);

    /* Exit to startup supervisor */

    process_exit(action);
}

static void power_draw(void)
{
    settings_header("KIMDECK | Power");

    if(power_pending){

        const char *message=
            power_pending==10?
            "Shut down KimDeck?":
            power_pending==11?
            "Reboot Linux system?":
            "Reload KimDeck launcher?";

        draw_text(12,65,message,0x44e5c1);

        draw_text(12,90,
            "Saved data will be flushed.",
            0xdce8e4);

        settings_button(
            12,150,222,45,"CANCEL");

        settings_button(
            246,150,222,45,"CONFIRM");

        return;
    }

    settings_button(
        12,52,456,55,"SHUTDOWN");

    settings_button(
        12,122,456,55,"REBOOT SYSTEM");

    settings_button(
        12,192,456,55,"RELOAD LAUNCHER");
}

static void power_touch(int x,int y)
{
    if(power_pending){

        if(y>=150 && y<195){

            if(x>=12 && x<234)
                power_pending=0;

            else if(x>=246 && x<468)
                power_execute(power_pending);
        }

    } else if(x>=12 && x<468){

        if(y>=52 && y<107)
            power_pending=POWER_SHUTDOWN;

        else if(y>=122 && y<177)
            power_pending=POWER_REBOOT;

        else if(y>=192 && y<247)
            power_pending=POWER_RELOAD;
    }

    power_draw();
}

#endif
