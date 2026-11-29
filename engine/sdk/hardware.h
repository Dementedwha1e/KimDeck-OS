
#ifndef KIMDECK_HARDWARE_H
#define KIMDECK_HARDWARE_H

#define HW_BAT "/sys/class/power_supply/battery/"
#define HW_USB "/sys/class/power_supply/usb/"
#define HW_AC  "/sys/class/power_supply/ac/"
#define HW_BL  "/sys/class/backlight/stmp3xxx-bl/"

#define HW_BATTERY_CAPACITY 1150

static int hw_present=-1;
static int hw_voltage=-1;
static int hw_current=0;
static int hw_percent=-1;
static int hw_charging=0;
static int hw_usb=0;
static int hw_ac=0;
static int hw_brightness=20;
static int hw_max_brightness=47;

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

    if(hw_present==1 &&
       hw_voltage>0 &&
       !hw_charging){

        hw_percent=
            hw_estimate_percent(hw_voltage);
    }

    int b=hw_read_int(HW_BL "brightness");
    int m=hw_read_int(HW_BL "max_brightness");

    if(m>0)
        hw_max_brightness=m;

    if(b>=0 && b<=hw_max_brightness)
        hw_brightness=b;
}

/* Change screen brightness */

static int hw_set_brightness(int value)
{
    if(value<5)
        value=5;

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

#endif
