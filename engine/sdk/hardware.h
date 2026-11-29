
#ifndef KIMDECK_HARDWARE_H
#define KIMDECK_HARDWARE_H

#define HW_BAT "/sys/class/power_supply/battery/"
#define HW_USB "/sys/class/power_supply/usb/"
#define HW_AC  "/sys/class/power_supply/ac/"
#define HW_BL  "/sys/class/backlight/stmp3xxx-bl/"

#define HW_BATTERY_CAPACITY 1150
#define HW_MIN_BRIGHTNESS 20

static int hw_present=-1;
static int hw_voltage=-1;
static int hw_current=0;
static int hw_percent=-1;
static int hw_percent_raw=-1;
static int hw_percent_filtered=-1;
static int hw_charging=0;
static int hw_usb=0;
static int hw_ac=0;
static int hw_brightness=20;
static int hw_max_brightness=47;
static int hw_saved_brightness=-1;

static void hw_restore_brightness(void);

static char hw_status[32];
static char hw_health[32];

/* Read Linux system information */

static int hw_read(
    const char *path,char *buf,int size)
{
    if(size<2)
        return -1;

    buf[0]=0;

    int fd=call3(5,(int)path,0,0);

    if(fd<0)
        return -1;

    int n=call3(3,fd,(int)buf,size-1);

    call3(6,fd,0,0);

    if(n<0)
        return -1;

    while(n>0 &&
         (buf[n-1]=='\n' ||
          buf[n-1]=='\r'))
        n--;

    buf[n]=0;

    return n;
}

/* Parse integer values */

static int hw_read_int(const char *path)
{
    char buf[32];

    if(hw_read(path,buf,sizeof(buf))<=0)
        return -1;

    int value=0;
    int sign=1;
    int i=0;

    if(buf[0]=='-'){
        sign=-1;
        i++;
    }

    if(buf[i]<'0' || buf[i]>'9')
        return -1;

    while(buf[i]>='0' && buf[i]<='9'){
        value=value*10+buf[i]-'0';
        i++;
    }

    return value*sign;
}

/* Estimate charge from battery voltage */

static int hw_estimate_percent(int uv)
{
    static const int volts[]={
        3300000,3500000,3600000,
        3700000,3750000,3800000,
        3900000,4000000,4100000,
        4200000
    };

    static const int levels[]={
        0,5,10,25,40,50,65,80,90,100
    };

    if(uv<=0)
        return -1;

    if(uv<=volts[0])
        return 0;

    if(uv>=volts[9])
        return 100;

    for(int i=1;i<10;i++){

        if(uv<=volts[i]){

            int part=uv-volts[i-1];
            int range=volts[i]-volts[i-1];
            int step=levels[i]-levels[i-1];

            return levels[i-1]+
                calc_divide(part*step,range);
        }
    }

    return -1;
}

/* Refresh hardware readings */

static void hw_refresh(void)
{
    hw_present=hw_read_int(HW_BAT "present");
    hw_voltage=hw_read_int(HW_BAT "voltage_now");
    hw_current=hw_read_int(HW_BAT "current_now");

    hw_usb=hw_read_int(HW_USB "online");
    hw_ac=hw_read_int(HW_AC "online");

    hw_read(HW_BAT "status",
        hw_status,sizeof(hw_status));

    hw_read(HW_BAT "health",
        hw_health,sizeof(hw_health));

    hw_charging=
        hw_present==1 &&
        hw_status[0]=='C';

    hw_percent=-1;
    hw_percent_raw=-1;

    if(hw_present==1 &&
       hw_voltage>0 &&
       !hw_charging){

        hw_percent_raw=
            hw_estimate_percent(hw_voltage);

        if(hw_percent_raw>=0){

            int target=hw_percent_raw*256;

            if(hw_percent_filtered<0)
                hw_percent_filtered=target;
            else
                hw_percent_filtered=
                    (hw_percent_filtered*3+target)>>2;

            hw_percent=
                (hw_percent_filtered+128)>>8;

            /* Do not delay critical battery warnings */

            if(hw_percent_raw<=5)
                hw_percent=hw_percent_raw;

        } else {
            hw_percent_filtered=-1;
        }

    } else {
        hw_percent_filtered=-1;
    }

    int b=hw_read_int(HW_BL "brightness");
    int m=hw_read_int(HW_BL "max_brightness");

    if(m>0)
        hw_max_brightness=m;

    if(b>=0 && b<=hw_max_brightness)
        hw_brightness=b;

    /* Restore preference once per launch */

    static int brightness_restored=0;

    if(!brightness_restored){
        brightness_restored=1;
        hw_restore_brightness();
    }
}

/* Change screen brightness */

static int hw_apply_brightness(int value)
{
    if(value<HW_MIN_BRIGHTNESS)
        value=HW_MIN_BRIGHTNESS;

    if(value>hw_max_brightness)
        value=hw_max_brightness;

    char buf[4];
    int n=0;

    if(value>=10){

        int tens=calc_divide(value,10);

        buf[n++]='0'+tens;
        buf[n++]='0'+value-tens*10;

    } else {
        buf[n++]='0'+value;
    }

    buf[n++]='\n';

    int fd=call3(
        5,(int)(HW_BL "brightness"),1,0);

    if(fd<0)
        return -1;

    int result=call3(4,fd,(int)buf,n);

    call3(6,fd,0,0);

    if(result!=n)
        return -1;

    hw_brightness=value;

    return 0;
}

/* Restore saved brightness */

static void hw_restore_brightness(void)
{
    unsigned char saved;

    if(storage_load("brightness",
                    &saved,sizeof(saved))<0)
        return;

    if(saved<HW_MIN_BRIGHTNESS || saved>hw_max_brightness)
        return;

    hw_saved_brightness=saved;

    if(hw_apply_brightness(saved)<0)
        logmsg("Brightness restore failed\n");
    else
        logmsg("Brightness restored\n");
}

/* Change and persist brightness */

static int hw_set_brightness(int value)
{
    if(hw_apply_brightness(value)<0)
        return -1;

    if(hw_brightness==hw_saved_brightness)
        return 0;

    unsigned char saved=hw_brightness;

    if(storage_save("brightness",
                    &saved,sizeof(saved))<0){

        logmsg("Brightness save failed\n");
        return -1;
    }

    hw_saved_brightness=saved;

    return 0;
}

#endif
