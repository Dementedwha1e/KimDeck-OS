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
    rect(0,0,W,H,KD_BG);

    outline(7,7,466,258,KD_BORDER);

    draw_text(16,17,
        "SYSTEM STARTUP",KD_DIM);

    draw_text(400,17,
        "UNIT " KIMDECK_UNIT,KD_DIM);

    splash_large_text(
        57,"KIMDECK",5,KD_ACCENT);

    splash_center(137,
        "ONE OF ONE",
        KD_MUTED);

    splash_center(161,
        "OS " KIMDECK_VERSION,
        KD_ACCENT);

    splash_center(183,
        "Developed by " KIMDECK_DEVELOPER,
        KD_TEXT);

    splash_center(202,
        "AI Development Assistant: " KIMDECK_ASSISTANT,
        KD_MUTED);

    rect(16,226,448,1,KD_BORDER);

    draw_text(16,239,
        "ARM926EJ-S / 32 MiB",KD_DIM);

    draw_text(368,239,
        "SYSTEM READY",KD_ACCENT);
}

static void splash_pause(void)
{
    struct {
        int sec;
        int nsec;
    } delay={2,0};

    register int r0 asm("r0")=(int)&delay;
    register int r1 asm("r1")=0;

    asm volatile("swi 0x9000a2"
        : "+r"(r0)
        : "r"(r1)
        : "memory","cc");
}

#endif
