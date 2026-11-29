#ifndef KIMDECK_SPLASH_H
#define KIMDECK_SPLASH_H

static void splash_center(int y,const char *s,u32 color)
{
    int len=0;

    while(s[len])
        len++;

    draw_text((W-len*8)/2,y,s,color);
}


static void splash_large_text(
    int y,const char *s,int scale,u32 color)
{
    int len=0;

    while(s[len])
        len++;

    int x=(W-len*8*scale)/2;

    while(*s){

        char c=*s++;

        if(c<32 || c>126)
            c='?';

        for(int row=0;row<16;row++){

            unsigned char bits=font[c-32][row];

            for(int col=0;col<8;col++){

                if(bits & (0x80>>col)){

                    rect(
                        x+col*scale,
                        y+row*scale,
                        scale,scale,color);
                }
            }
        }

        x+=8*scale;
    }
}

static void splash_draw(void)
{
    rect(0,0,W,H,0x080e10);

    outline(7,7,466,258,0x31594c);

    draw_text(16,17,
        "SYSTEM STARTUP",0x67877c);

    draw_text(400,17,
        "UNIT " KIMDECK_UNIT,0x67877c);

    splash_large_text(
        57,"KIMDECK",5,0x44e5c1);

    splash_center(137,
        "ONE OF ONE",
        0xaab9c8);

    splash_center(161,
        "OS " KIMDECK_VERSION,
        0x44e5c1);

    splash_center(183,
        "Developed by " KIMDECK_DEVELOPER,
        0xdce8e4);

    splash_center(202,
        "AI Development Assistant: " KIMDECK_ASSISTANT,
        0xaab9c8);

    rect(16,226,448,1,0x31594c);

    draw_text(16,239,
        "ARM926EJ-S / 32 MiB",0x67877c);

    draw_text(368,239,
        "SYSTEM READY",0x44e5c1);
}

static void splash_pause(void)
{
    struct {
        int sec;
        int nsec;
    } delay={4,0};

    register int r0 asm("r0")=(int)&delay;
    register int r1 asm("r1")=0;

    asm volatile("swi 0x9000a2"
        : "+r"(r0)
        : "r"(r1)
        : "memory","cc");
}

#endif
