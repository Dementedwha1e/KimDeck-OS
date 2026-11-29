
#ifndef KIMDECK_SETTINGS_H
#define KIMDECK_SETTINGS_H

static int settings_page=0;
static int settings_confirm=0;
static int settings_error=0;
static int storage_secret_taps=0;
static int storage_secret_open=0;

/* Format integers without libc */

static void settings_number(int n,char *out)
{
    char tmp[12];
    int i=0;
    int j=0;

    if(n<0){
        out[0]='?';
        out[1]=0;
        return;
    }

    do {
        int q=calc_divide(n,10);
        tmp[i++]='0'+n-q*10;
        n=q;
    } while(n>0 && i<11);

    while(i>0)
        out[j++]=tmp[--i];

    out[j]=0;
}

/* Common button */

static void settings_button(
    int x,int y,int w,int h,
    const char *label)
{
    rect(x,y,w,h,0x232c36);
    outline(x,y,w,h,0x5a6e82);

    draw_text(
        x+(w-file_len(label)*8)/2,
        y+(h-16)/2,
        label,0xffffff);
}

/* Battery indicator */

static void settings_battery_icon(int x,int y)
{
    rect(x,y,132,22,0x1c242e);

    if(hw_present==0){

        draw_text(x+8,y+3,
            hw_usb==1?"USB POWER":
            hw_ac==1?"AC POWER":"NO BATTERY",
            0x44e5c1);

        return;
    }

    outline(x,y+3,32,16,0xaab9c8);
    rect(x+32,y+7,3,8,0xaab9c8);

    if(hw_charging){

        draw_text(x+44,y+3,
            "CHG",0xe7c36c);

        return;
    }

    if(hw_percent<0){

        draw_text(x+44,y+3,
            "?",0xaab9c8);

        return;
    }

    u32 color=0x44e5c1;

    if(hw_percent<=10)
        color=0xef5555;
    else if(hw_percent<=20)
        color=0xe7c36c;

    int fill=calc_divide(
        hw_percent*28,100);

    rect(x+2,y+5,fill,12,color);

    char num[12];

    settings_number(hw_percent,num);

    draw_text(x+44,y+3,"~",color);
    draw_text(x+52,y+3,num,color);

    draw_text(
        x+52+file_len(num)*8,
        y+3,"%",color);
}

/* Common Settings header */

static void settings_header(const char *name)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,name,0x44e5c1);

    settings_button(
        390,5,80,28,
        settings_page==0?"HOME":"BACK");
}

/* Brightness presets */

static const int brightness_presets[3]={
    20,34,47
};

static int settings_brightness_preset(void)
{
    int best=0;
    int distance=1000;

    for(int i=0;i<3;i++){

        int d=hw_brightness-brightness_presets[i];

        if(d<0)
            d=-d;

        if(d<distance){
            distance=d;
            best=i;
        }
    }

    return best;
}

/* Main Settings screen */

static void settings_main(void)
{
    settings_header("KIMDECK | Settings");

    draw_text(14,48,
        "Screen brightness",0xdce8e4);

    const char *presets[3]={
        "LOW","MED","HIGH"
    };

    int active=settings_brightness_preset();

    for(int i=0;i<3;i++){

        int x=12+i*156;
        int selected=(i==active);

        rect(x,72,144,32,
            selected?0x235c53:0x232c36);

        outline(x,72,144,32,
            selected?0x44e5c1:0x5a6e82);

        draw_text(
            x+(144-file_len(presets[i])*8)/2,
            80,presets[i],
            selected?0x44e5c1:0xffffff);
    }

    const char *labels[6]={
        "System Info / About","Battery",
        "Storage","Game Records",
        "Maintenance","Power"
    };

    for(int i=0;i<6;i++){

        int x=12+(i%2)*234;
        int y=116+(i/2)*47;

        settings_button(
            x,y,222,39,labels[i]);
    }

    if(settings_error)
        draw_text(12,256,
            "Brightness write failed",
            0xef5555);
}

/* System information */

static void settings_system(void)
{
    settings_header("KIMDECK | System Info");

    draw_text(12,48,
        "Software: " KIMDECK_NAME " " KIMDECK_VERSION,
        0xdce8e4);

    draw_text(12,68,
        "CPU: ARM926EJ-S / STMP378X",
        0xdce8e4);

    draw_text(12,88,
        "Kernel: Linux 2.6.30",
        0xdce8e4);

    draw_text(12,108,
        "Display: 480 x 272",
        0xdce8e4);

    draw_text(12,128,
        "Physical RAM: 32 MB",
        0xdce8e4);

    char buf[512];

    if(hw_read("/proc/meminfo",
               buf,sizeof(buf))>0){

        int row=0;
        int col=0;
        char line[57];

        for(int i=0;buf[i] && row<4;i++){

            if(buf[i]=='\n' || col==56){

                line[col]=0;

                draw_text(
                    12,150+row*16,
                    line,0x44e5c1);

                row++;
                col=0;

                if(buf[i]=='\n')
                    continue;
            }

            line[col++]=buf[i];
        }
    }

    draw_text(12,224,
        "Uptime (seconds):",0xaab9c8);

    if(hw_read("/proc/uptime",
               buf,sizeof(buf))>0){

        for(int i=0;buf[i];i++){

            if(buf[i]==' '){
                buf[i]=0;
                break;
            }
        }

        draw_text(164,224,
            buf,0x44e5c1);
    }

    settings_button(
        246,244,222,24,"ABOUT KIMDECK");
}

#include "about.h"

/* Battery information */

static void settings_battery(void)
{
    settings_header("KIMDECK | Battery");

    settings_battery_icon(12,48);

    draw_text(12,84,
        hw_present==1?
        "Battery installed":
        hw_present==0?
        "No battery installed":
        "Battery presence unknown",
        0xdce8e4);

    draw_text(12,108,
        "Original battery: 1150 mAh",
        0xaab9c8);

    if(hw_present==1){

        char num[12];

        draw_text(12,132,
            "Voltage (mV):",0xdce8e4);

        settings_number(
            calc_divide(hw_voltage,1000),
            num);

        draw_text(160,132,num,0x44e5c1);

        draw_text(12,156,
            "Status:",0xdce8e4);

        draw_text(160,156,
            hw_status,0x44e5c1);

        draw_text(12,180,
            "Health:",0xdce8e4);

        draw_text(160,180,
            hw_health,0x44e5c1);

    } else {

        draw_text(12,132,
            "Battery readings unavailable.",
            0xaab9c8);
    }

    draw_text(12,208,
        hw_usb==1?
        "USB power: Connected":
        "USB power: Not detected",
        0xdce8e4);

    draw_text(12,232,
        "Charge percentage is estimated.",
        0xaab9c8);
}

/* Storage screen */

static void settings_storage(void)
{
    settings_header("KIMDECK | Storage");

    if(storage_secret_open){

        rect(30,60,420,174,0x1c242e);
        outline(30,60,420,174,0x44e5c1);

        draw_text(180,76,
            "SECRET UNLOCKED",0x44e5c1);

        draw_text(140,116,
            "I used to be a dictionary.",
            0xdce8e4);

        draw_text(180,140,
            "Now look at me.",
            0xdce8e4);

        draw_text(180,176,
            "- Dementedwha1e",
            0x44e5c1);

        draw_text(152,208,
            "Tap anywhere to dismiss",
            0xaab9c8);

        return;
    }

    int total,used,available;
    char num[12];

    if(storage_capacity(
        &total,&used,&available)<0){

        draw_text(12,65,
            "Storage readings unavailable.",
            0xef5555);

        draw_text(12,95,
            "Check SD card mount.",
            0xaab9c8);

        return;
    }

    draw_text(12,50,
        "SD CARD | FAT32",0x44e5c1);

    int values[3]={total,used,available};

    const char *labels[3]={
        "Total:","Used:","Free:"
    };

    for(int i=0;i<3;i++){

        int y=80+i*24;

        draw_text(12,y,labels[i],0xdce8e4);

        settings_number(values[i],num);

        draw_text(180,y,num,0x44e5c1);

        draw_text(180+file_len(num)*8,y,
            " MiB",0x44e5c1);
    }

    int percent=calc_divide(used*100,total);
    int fill=calc_divide(percent*452,100);

    if(used>0 && fill<2)
        fill=2;

    u32 color=0x44e5c1;

    if(percent>=90)
        color=0xef5555;
    else if(percent>=75)
        color=0xe7c36c;

    rect(12,162,456,22,0x232c36);
    outline(12,162,456,22,0x5a6e82);

    if(fill>0)
        rect(14,164,fill,18,color);

    if(used>0 && percent==0){

        draw_text(12,196,"<1% used",color);

    } else {

        settings_number(percent,num);

        draw_text(12,196,num,color);

        draw_text(12+file_len(num)*8,196,
            "% used",color);
    }

    draw_text(12,236,
        "Mount: /tmp/sdcard",0xaab9c8);
}

/* Game record management */

static void settings_records(void)
{
    settings_header("KIMDECK | Game Records");

    if(settings_confirm){

        draw_text(12,65,
            "Erase all saved high scores?",
            0xef5555);

        draw_text(12,90,
            "This cannot be undone.",
            0xdce8e4);

        settings_button(
            12,150,222,45,"CANCEL");

        settings_button(
            246,150,222,45,"CONFIRM");

    } else {

        draw_text(12,65,
            "Persistent game records",
            0xdce8e4);

        settings_button(
            100,130,280,48,
            "RESET ALL RECORDS");
    }
}

#include "../sdk/power.h"
#include "maintenance.h"

/* Draw selected screen */

static void settings_draw(void)
{
    switch(settings_page){

        case 0:
            settings_main();
            break;

        case 1:
            settings_system();
            break;

        case 2:
            settings_battery();
            break;

        case 3:
            settings_storage();
            break;

        case 4:
            settings_records();
            break;

        case 5:
            maintenance_draw();
            break;

        case 6:
            power_draw();
            break;

        case 7:
            about_draw();
            break;
    }
}

/* Settings touch handler */

static int settings_touch(int x,int y)
{
    /* Storage Easter egg */

    if(settings_page==3){

        if(storage_secret_open){
            storage_secret_open=0;
            storage_secret_taps=0;
            settings_draw();
            return 0;
        }

        if(x>=12 && x<468 &&
           y>=162 && y<184){

            storage_secret_taps++;

            if(storage_secret_taps>=5){
                storage_secret_open=1;
                storage_secret_taps=0;
                settings_draw();
            }

            return 0;
        }

        storage_secret_taps=0;

    } else {
        storage_secret_taps=0;
        storage_secret_open=0;
    }

    if(x>=390 && x<470 &&
       y>=5 && y<33){

        if(settings_page==0)
            return 1;

        if(settings_page==7){

            settings_page=1;

        } else if(settings_page==5 &&
           maintenance_page!=0){

            if(maintenance_page==6 ||
               maintenance_page==7)
                maintenance_page=5;
            else
                maintenance_page=0;

        } else {

            settings_page=0;
            settings_confirm=0;
            power_pending=0;
            maintenance_page=0;
        }

    } else if(settings_page==0){

        if(y>=72 && y<104){

            for(int i=0;i<3;i++){

                int bx=12+i*156;

                if(x>=bx && x<bx+144){

                    settings_error=
                        hw_set_brightness(
                            brightness_presets[i])<0;

                    break;
                }
            }

        } else {

            for(int i=0;i<6;i++){

                int bx=12+(i%2)*234;
                int by=116+(i/2)*47;

                if(x>=bx && x<bx+222 &&
                   y>=by && y<by+39){

                    settings_page=i+1;
                    break;
                }
            }
        }

    } else if(settings_page==1){

        if(x>=246 && x<468 &&
           y>=244 && y<268){

            settings_page=7;
            logmsg("Opened About KimDeck\n");
        }

    } else if(settings_page==5){

        maintenance_touch(x,y);

    } else if(settings_page==6){

        power_touch(x,y);
        return 0;

    } else if(settings_page==4){

        if(settings_confirm){

            if(y>=150 && y<195){

                if(x>=246 && x<468)
                    records_reset();

                settings_confirm=0;
            }

        } else if(x>=100 && x<380 &&
                  y>=130 && y<178){

            settings_confirm=1;
        }
    }

    hw_refresh();
    settings_draw();

    return 0;
}

static void settings_open(void)
{
    storage_secret_taps=0;
    storage_secret_open=0;

    power_pending=0;
    maintenance_page=0;
    settings_page=0;
    settings_confirm=0;
    settings_error=0;

    hw_refresh();
    settings_draw();
}

#endif

