#ifndef KIMDECK_GRAPHICS_H
#define KIMDECK_GRAPHICS_H


#include "../font.h"

typedef unsigned int u32;
typedef unsigned short u16;

#define W 480
#define H 272

static volatile u32 *fb;

struct input_event {
    u32 sec, usec;
    u16 type, code;
    int value;
};

static int call3(int n, int a, int b, int c)
{
    register int r0 asm("r0") = a;
    register int r1 asm("r1") = b;
    register int r2 asm("r2") = c;

    switch (n) {
    case 3:
        asm volatile("swi 0x900003" : "+r"(r0)
                     : "r"(r1), "r"(r2) : "memory","cc");
        break;
    case 4:
        asm volatile("swi 0x900004" : "+r"(r0)
                     : "r"(r1), "r"(r2) : "memory","cc");
        break;
    case 5:
        asm volatile("swi 0x900005" : "+r"(r0)
                     : "r"(r1), "r"(r2) : "memory","cc");
        break;
    case 6:
        asm volatile("swi 0x900006" : "+r"(r0)
                     : "r"(r1) : "memory","cc");
        break;
    }
    return r0;
}

static void logmsg(const char *s)
{
    int n=0;
    while(s[n]) n++;
    call3(4,1,(int)s,n);
}

static int init_fb(void)
{
    int fd=call3(5,(int)"/dev/fb/0",2,0);
    if(fd<0) return -1;

    u32 args[6]={0,W*H*4,3,1,(u32)fd,0};
    register u32 r0 asm("r0")=(u32)args;
    asm volatile("swi 0x90005a" : "+r"(r0)
                 : : "memory","cc");

    if(r0>=0xfffff001u) return -1;
    fb=(volatile u32 *)r0;
    return 0;
}

static void pixel(int x,int y,u32 color)
{
    if(x>=0 && x<W && y>=0 && y<H)
        fb[y*W+x]=color;
}

static void rect(int x,int y,int w,int h,u32 color)
{
    if(x<0){w+=x;x=0;}
    if(y<0){h+=y;y=0;}
    if(x+w>W)w=W-x;
    if(y+h>H)h=H-y;
    if(w<=0 || h<=0)return;

    for(int yy=y;yy<y+h;yy++)
        for(int xx=x;xx<x+w;xx++)
            fb[yy*W+xx]=color;
}

static void outline(int x,int y,int w,int h,u32 color)
{
    rect(x,y,w,1,color);
    rect(x,y+h-1,w,1,color);
    rect(x,y,1,h,color);
    rect(x+w-1,y,1,h,color);
}

static void draw_char(int x,int y,char c,u32 color)
{
    if(c<32 || c>126)c='?';
    for(int row=0;row<16;row++){
        unsigned char bits=font[c-32][row];
        for(int col=0;col<8;col++)
            if(bits & (0x80>>col))
                pixel(x+col,y+row,color);
    }
}

static void draw_text(int x,int y,const char *s,u32 color)
{
    while(*s){
        draw_char(x,y,*s++,color);
        x+=8;
    }
}


#endif
