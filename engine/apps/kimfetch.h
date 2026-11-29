#ifndef KIMDECK_KIMFETCH_H
#define KIMDECK_KIMFETCH_H

/* Print unsigned integers without libc. */

static void kimfetch_number(u32 value)
{
    static const u32 powers[]={
        1000000000,100000000,10000000,
        1000000,100000,10000,
        1000,100,10,1
    };

    int started=0;

    for(int i=0;i<10;i++){

        int digit=0;

        while(value>=powers[i]){
            value-=powers[i];
            digit++;
        }

        if(digit || started || i==9){
            term_putchar('0'+digit);
            started=1;
        }
    }
}

/* Read a named field from /proc/meminfo. */

static int kimfetch_mem_value(
    const char *buf,const char *key)
{
    while(*buf){

        int i=0;

        while(key[i] && buf[i]==key[i])
            i++;

        if(!key[i]){

            const char *p=buf+i;

            while(*p==' ' || *p=='\t')
                p++;

            if(*p<'0' || *p>'9')
                return -1;

            int value=0;

            while(*p>='0' && *p<='9'){

                if(value>100000000)
                    return -1;

                value=value*10+*p-'0';
                p++;
            }

            return value;
        }

        while(*buf && *buf!='\n')
            buf++;

        if(*buf)
            buf++;
    }

    return -1;
}

/* Recognize standalone kimfetch commands. */

static int kimfetch_matches(const char *s)
{
    const char *name="kimfetch";

    while(*s==' ' || *s=='\t')
        s++;

    while(*name && *s==*name){
        s++;
        name++;
    }

    if(*name)
        return 0;

    while(*s==' ' || *s=='\t')
        s++;

    return *s==0;
}

/* Display system identity and live readings. */

static void kimfetch_run(void)
{
    char mem[2048];
    char buf[64];

    hw_refresh();

    term_print(
        "KIMDECK " KIMDECK_UNIT
        " - ONE OF ONE\n");

    term_print(
        "OS: " KIMDECK_NAME " "
        KIMDECK_VERSION "\n");

    term_print("Kernel: Linux ");

    if(hw_read(
        "/proc/sys/kernel/osrelease",
        buf,sizeof(buf))>0){

        term_print(buf);

    } else {

        term_print("Unknown");
    }

    term_putchar('\n');

    term_print(
        "CPU: ARM926EJ-S | LCD: 480x272\n");

    /* Memory information */

    term_print("RAM: ");

    if(hw_read(
        "/proc/meminfo",
        mem,sizeof(mem))>0){

        int total=kimfetch_mem_value(
            mem,"MemTotal:");

        int free=kimfetch_mem_value(
            mem,"MemFree:");

        if(total>0 && free>=0 && free<=total){

            kimfetch_number(free);
            term_print(" / ");
            kimfetch_number(total);
            term_print(" KiB free");

        } else {

            term_print("Unavailable");
        }

    } else {

        term_print("Unavailable");
    }

    term_putchar('\n');

    /* SD card capacity */

    int total,used,available;

    term_print("SD: ");

    if(storage_capacity(
        &total,&used,&available)==0){

        kimfetch_number(used);
        term_print(" / ");
        kimfetch_number(total);
        term_print(" MiB used");

    } else {

        term_print("Unavailable");
    }

    term_putchar('\n');

    /* System uptime */

    term_print("Uptime: ");

    if(hw_read(
        "/proc/uptime",
        buf,sizeof(buf))>0 &&
        buf[0]>='0' && buf[0]<='9'){

        int i=0;

        while((buf[i]>='0' &&
               buf[i]<='9') ||
               buf[i]=='.'){

            term_putchar(buf[i]);
            i++;
        }

        term_print(" sec");

    } else {

        term_print("Unavailable");
    }

    term_putchar('\n');

    /* Battery information */

    term_print("Battery: ");

    if(hw_present==0){

        term_print("Not detected");

    } else if(hw_charging){

        term_print("Charging");

    } else if(hw_percent>=0){

        kimfetch_number(hw_percent);
        term_print("% (estimated)");

    } else {

        term_print("Unavailable");
    }

    term_putchar('\n');
}

#endif
