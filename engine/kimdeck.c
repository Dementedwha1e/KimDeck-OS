#include "version.h"
#include "sdk/theme.h"


#include "font.h"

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

    case 19:
        asm volatile("swi 0x900013" : "+r"(r0)
                     : "r"(r1), "r"(r2) : "memory","cc");
        break;

    default:
        return -38;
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

static const char *names[6]={
    "Notes","Reader","Calculator",
    "Games","Files","Settings"
};

static void draw_button(int index,int selected)
{
    static const char *descriptions[6]={
        "Write and edit",
        "Text documents",
        "Quick calculations",
        "Game Center",
        "Browse SD card",
        "System and tools"
    };

    static const char *numbers[6]={
        "01","02","03","04","05","06"
    };

    int col=index%2;
    int row=index/2;

    int x=20+col*235;
    int y=55+row*70;
    int w=205,h=58;

    int active=index==selected;

    u32 bg=active?KD_SELECTED:KD_PANEL;
    u32 edge=active?KD_ACCENT:KD_TILE_BORDER;

    rect(x,y,w,h,bg);
    outline(x,y,w,h,edge);

    rect(x,y,3,h,edge);

    draw_text(
        x+14,y+8,names[index],
        active?KD_ACCENT:KD_TEXT);

    draw_text(
        x+w-24,y+8,numbers[index],
        KD_DIM);

    draw_text(
        x+14,y+32,descriptions[index],
        KD_SECONDARY);
}

static void settings_battery_icon(int x,int y);

static int recovery_active=0;

static void draw_menu(int selected)
{
    rect(0,0,W,H,KD_BG);
    rect(0,0,W,38,KD_HEADER);

    if(recovery_active){

        draw_text(12,11,
            "FALLBACK [RECOVERY]",KD_WARNING);

    } else {

        draw_text(12,3,
            "KIMDECK " KIMDECK_UNIT,
            KD_ACCENT);

        draw_text(12,21,
            KIMDECK_VERSION " | ONE OF ONE",
            KD_MUTED);
    }

    rect(0,38,W,1,KD_BORDER);

    for(int i=0;i<6;i++)
        draw_button(i,selected);

    settings_battery_icon(340,8);

    rect(0,254,W,18,KD_HEADER);

    rect(12,260,6,6,
        recovery_active?KD_WARNING:KD_ACCENT);

    draw_text(26,254,
        recovery_active?
        "RECOVERY ACTIVE":"SYSTEM READY",
        KD_SECONDARY);

    rect(300,254,180,18,KD_NAV);

    draw_text(350,254,
        "TERMINAL >",KD_ACCENT);
}

static int hit_test(int x,int y)
{
    int col=-1,row=-1;

    if(x>=20 && x<225)col=0;
    if(x>=255 && x<460)col=1;

    if(y>=55 && y<113)row=0;
    if(y>=125 && y<183)row=1;
    if(y>=195 && y<253)row=2;

    if(col<0 || row<0)return -1;
    return row*2+col;
}

#include "apps/calculator.h"
#include "apps/files.h"
#include "apps/reader.h"
#include "apps/notes.h"
#include "sdk/storage.h"
#include "sdk/process.h"
#include "sdk/records.h"

static u32 clock_ms(void);

#include "apps/games/minesweeper.h"
#include "apps/games/snake.h"
#include "apps/games/game2048.h"
#include "apps/games/center.h"
#include "apps/games/external.h"

static int current_app = -1;

#include "sdk/hardware.h"
#include "apps/splash.h"
#include "apps/settings.h"
#include "apps/terminal.h"
#include "apps/recovery.h"
#include "keyboard.h"

static void sys_exit(int code)
{
    register int r0 asm("r0")=code;
    asm volatile("swi 0x900001" : "+r"(r0)
                 : : "memory","cc");
    for(;;){}
}


static u32 clock_ms(void)
{
    struct {
        int sec;
        int nsec;
    } ts;

    register int r0 asm("r0")=1;
    register int r1 asm("r1")=(int)&ts;

    asm volatile("swi 0x900107"
        : "+r"(r0)
        : "r"(r1)
        : "memory","cc");

    if(r0<0)
        return 0;

    unsigned int ns=ts.nsec;
    unsigned int ms=0;

    while(ns>=1000000){
        ns-=1000000;
        ms++;
    }

    return (u32)ts.sec*1000+ms;
}

#include "apps/removal.h"

void _start(void)
{
    if(removal_detect())
        removal_run();

    logmsg("KIMDECK " KIMDECK_VERSION "\n");

    if(init_fb()<0){
        logmsg("Framebuffer failed\n");
        sys_exit(1);
    }

    int touch=call3(5,(int)"/dev/input/event0",0,0);
    if(touch<0){
        logmsg("Touchscreen failed\n");
        sys_exit(1);
    }

    keyboard_fd=call3(
        5,(int)"/dev/kpp",2,0);

    struct pollfd devices[2];

    devices[0].fd=touch;
    devices[0].events=1;
    devices[0].revents=0;

    devices[1].fd=keyboard_fd;
    devices[1].events=0x41;
    devices[1].revents=0;

    if(keyboard_fd>=0)
        logmsg("Physical keyboard online\n");
    else
        logmsg("Keyboard unavailable\n");

    records_load();
    hw_refresh();

    recovery_active=recovery_detect();

    if(recovery_active){

        logmsg("Recovery Mode active\n");
        recovery_open();

    } else {

        splash_draw();
        logmsg("Startup splash displayed\n");
        splash_pause();

        draw_menu(0);
    }

    logmsg("Native touchscreen UI ready\n");

    int x=0,y=0,pressure=0;
    int have_x=0,have_y=0;
    int active=0;
    int selected=0;
    struct input_event ev;

    while(1){
        int ready=input_poll(devices,2);

        static u32 last_hw=0;

        u32 hw_now=clock_ms();

        if(hw_now-last_hw>=15000){

            last_hw=hw_now;
            hw_refresh();

            if(current_app==-1)
                settings_battery_icon(340,8);

            if(current_app==5 && settings_page!=4)
                settings_draw();
        }

        static u32 last_tick=0;

        if(current_app==7){

            u32 now=clock_ms();

            if(sn_paused || sn_dead || sn_won){
                last_tick=now;
            }
            else if(now-last_tick>=200){
                last_tick=now;
                sn_tick();
                sn_draw();
            }

        } else {
            last_tick=0;
        }

        if(ready<0)
            break;

        if(devices[1].revents&0x41)
            keyboard_handle();

        if(devices[1].revents&0x38){
            devices[1].fd=-1;
            logmsg("Keyboard disconnected\n");
        }

        if(devices[0].revents&0x38)
            break;

        if(!(devices[0].revents&1))
            continue;

        if(call3(3,touch,(int)&ev,16)!=16)
            break;

        if(ev.type==3){
            if(ev.code==0){x=ev.value;have_x=1;}
            if(ev.code==1){y=ev.value;have_y=1;}
            if(ev.code==24)pressure=ev.value;
        }

        if(ev.type==0 && ev.code==0){
            if(pressure>0 && !active && have_x && have_y){
                int sx=(-9697*x-16*y+37029368)>>16;
                int sy=(-39*x-4908*y+19889754)>>16;

                if(current_app==RECOVERY_APP){

                    recovery_touch(sx,sy);

                } else if(current_app == 5){

                    if(settings_touch(sx,sy)){
                        current_app=-1;
                        draw_menu(selected);
                        logmsg("Returned Home\n");
                    }

                } else if(current_app == 10){

                    if(term_touch(sx,sy)){
                        current_app=-1;
                        draw_menu(selected);
                        logmsg("Returned Home\n");
                    }

                } else if(current_app == 9){

                    if(ext_touch(sx,sy)){
                        current_app=6;
                        games_draw();
                    }

                } else if(current_app == 6){

                    int game=games_touch(sx,sy);

                    if(game==4){

                        current_app=9;
                        ext_scan();
                        ext_draw();

                        logmsg("Opened Installed Games\n");
                    }

                    if(game==-1){
                        current_app=-1;
                        draw_menu(selected);
                    }

                    if(game==1){
                        current_app=3;
                        ms_reset();
                        ms_draw();
                    }

                    if(game==2){
                        current_app=7;
                        sn_reset();
                        sn_draw();
                    }

                    if(game==3){
                        current_app=8;
                        g2_reset();
                        g2_draw();
                    }

                } else if(current_app == 8){

                    if(g2_touch(sx,sy)){
                        current_app=6;
                        games_draw();
                    }

                } else if(current_app == 7){

                    if(sn_touch(sx,sy)){
                        current_app=6;
                        games_draw();
                    }

                } else if(current_app == 3){
                    if(ms_touch(sx,sy)){
                        current_app=6;
                        games_draw();
                        logmsg("Returned Home\n");
                    }
                } else if(current_app == 0){
                    if(note_touch(sx,sy)){
                        current_app=-1;
                        draw_menu(selected);
                        logmsg("Returned Home\n");
                    }
                } else if(current_app == 1){
                    int action=reader_touch(sx,sy);

                    if(action==1){
                        current_app=-1;
                        draw_menu(selected);
                        logmsg("Returned Home\n");
                    }

                    if(action==2){
                        current_app=4;
                        file_draw();
                        logmsg("Returned to Files\n");
                    }

                } else if(current_app == 4){

                    int opened=0;

                    if(sx>=360 && sx<468 &&
                       sy>=233 && sy<263 &&
                       file_selected>=0 &&
                       file_selected<file_count){

                        int index=file_selected;

                        char *name=file_names[index];

                        int len=file_len(name);

                        if(file_types[index]==8 &&
                           file_readable(name)){

                            char path[FILE_PATH];

                            int plen=file_len(file_path);

                            if(plen+len+2<=FILE_PATH){

                                file_copy(
                                    path,file_path,FILE_PATH);

                                path[plen++]='/';

                                file_copy(
                                    path+plen,name,
                                    FILE_PATH-plen);

                                if(reader_open(path,name)==0){
                                    current_app=1;
                                    opened=1;
                                    logmsg("Opened document\n");
                                }
                            }
                        }
                    }

                    if(opened){
                        active=1;
                        continue;
                    }

                    if(file_touch(sx,sy)){
                        current_app = -1;
                        draw_menu(selected);
                        logmsg("Returned Home\n");
                    }
                } else if(current_app == 2){
                    if(calc_touch(sx,sy)){
                        current_app = -1;
                        draw_menu(selected);
                        logmsg("Returned Home\n");
                    }
                } else {

                    if(recovery_active &&
                       sx>=0 && sx<330 &&
                       sy>=0 && sy<38){

                        recovery_open();
                        active=1;
                        continue;
                    }

                    if(sx>=300 && sx<480 &&
                       sy>=254 && sy<272){

                        current_app=10;
                        term_reset();
                        term_draw();

                        logmsg("Opened Terminal\n");

                        active=1;
                        continue;
                    }

                    int hit=hit_test(sx,sy);

                    if(hit==5){
                        current_app=5;
                        settings_open();
                        logmsg("Opened Settings\n");

                        active=1;
                        continue;
                    }

                    if(hit>=0){
                        selected=hit;

                        if(hit==3){
                            current_app=6;
                            games_draw();
                            logmsg("Opened Game Center\n");
                        } else if(hit==0){
                            current_app=0;
                            note_new();
                            note_draw();
                            logmsg("Opened Notes\n");
                        } else if(hit==4 || hit==1){
                            current_app=4;
                            file_reader_mode=(hit==1);
                            file_reset();
                            file_draw();
                            logmsg("Opened Files\n");
                        } else if(hit==2){
                            current_app=2;
                            calc_reset();
                            calc_draw();
                            logmsg("Opened Calculator\n");
                        } else {
                            draw_menu(selected);
                            logmsg("Selected: ");
                            logmsg(names[selected]);
                            logmsg("\n");
                        }
                    }
                }
                active=1;
            }
            if(pressure==0)active=0;
        }
    }

    call3(6,touch,0,0);
    sys_exit(0);
}

void *memcpy(void *dest, const void *src, unsigned int n)
{
    unsigned char *d = dest;
    const unsigned char *s = src;

    while(n--)
        *d++ = *s++;

    return dest;
}

void *memset(void *dest, int value, unsigned int n)
{
    unsigned char *d = dest;

    while(n--)
        *d++ = (unsigned char)value;

    return dest;
}
