
#ifndef KIMDECK_TERMINAL_H
#define KIMDECK_TERMINAL_H

#define TERM_COLS 56
#define TERM_ROWS 10
#define TERM_HISTORY 128
#define TERM_CMD_MAX 256

static char term_lines[TERM_HISTORY][TERM_COLS+1];
static char term_command[TERM_CMD_MAX];
static char term_previous[TERM_CMD_MAX];

static int term_count=1;
static int term_column=0;
static int term_length=0;
static int term_scroll=0;

/* Redirect a file descriptor */

static int term_dup2(int oldfd,int newfd)
{
    register int r0 asm("r0")=oldfd;
    register int r1 asm("r1")=newfd;

    asm volatile("swi 0x90003f"
        : "+r"(r0)
        : "r"(r1)
        : "memory","cc");

    return r0;
}

/* Execute BusyBox shell command */

static int term_exec(const char *command)
{
    const char *argv[4];

    argv[0]="/bin/sh";
    argv[1]="-c";
    argv[2]=command;
    argv[3]=0;

    const char *env[3];

    env[0]="PATH=/bin:/sbin:/usr/bin:/usr/sbin";
    env[1]="HOME=/tmp/sdcard";
    env[2]=0;

    register int r0 asm("r0")=(int)"/bin/sh";
    register int r1 asm("r1")=(int)argv;
    register int r2 asm("r2")=(int)env;

    asm volatile("swi 0x90000b"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    return r0;
}

/* Append a terminal line */

static void term_newline(void)
{
    if(term_count>=TERM_HISTORY){

        for(int i=1;i<TERM_HISTORY;i++)
            file_copy(
                term_lines[i-1],
                term_lines[i],
                TERM_COLS+1);

    } else {
        term_count++;
    }

    term_column=0;
    term_lines[term_count-1][0]=0;
}

/* Append output character */

static void term_putchar(char c)
{
    if(c=='\r')
        return;

    if(c=='\n'){
        term_newline();
        return;
    }

    if(c=='\t')
        c=' ';

    if(c<32 || c>126)
        c='?';

    if(term_column>=TERM_COLS)
        term_newline();

    term_lines[term_count-1][term_column++]=c;
    term_lines[term_count-1][term_column]=0;
}

static void term_print(const char *s)
{
    while(*s)
        term_putchar(*s++);
}

/* Clear terminal */

static void term_clear(void)
{
    term_count=1;
    term_column=0;
    term_scroll=0;

    term_lines[0][0]=0;
}

/* Initialize terminal */

static void term_reset(void)
{
    term_clear();

    term_length=0;
    term_command[0]=0;
    term_previous[0]=0;

    term_print("KimDeck Terminal\n");
    term_print("Linux 2.6.30 | ARMv5TEJ\n");
    term_print("Root shell - use with care.\n\n");
}

#include "kimfetch.h"

/* Execute command and collect output */

static void term_run(void)
{
    if(!term_length)
        return;

    term_print("/ # ");
    term_print(term_command);
    term_putchar('\n');

    file_copy(
        term_previous,
        term_command,
        TERM_CMD_MAX);

    if(kimfetch_matches(term_command)){

        kimfetch_run();

        term_length=0;
        term_command[0]=0;
        term_scroll=0;

        return;
    }

    int pid=process_fork();

    if(pid==0){

        int input=call3(
            5,(int)"/dev/null",0,0);

        int output=call3(
            5,(int)"/tmp/kimdeck-terminal.out",
            0x241,0600);

        if(input<0 || output<0)
            process_exit(126);

        if(term_dup2(input,0)<0 ||
           term_dup2(output,1)<0 ||
           term_dup2(output,2)<0)
            process_exit(126);

        call3(6,input,0,0);
        call3(6,output,0,0);

        term_exec(term_command);

        process_exit(127);
    }

    if(pid<0){
        term_print("Process creation failed.\n");
    } else {

        int status=0;
        int result;

        do {
            result=process_wait(pid,&status);
        } while(result==-4);

        int fd=call3(
            5,(int)"/tmp/kimdeck-terminal.out",
            0,0);

        if(fd>=0){

            char buffer[256];

            int total=0;
            int n;

            while(total<32768){

                n=call3(
                    3,fd,(int)buffer,256);

                if(n<=0)
                    break;

                for(int i=0;i<n;i++)
                    term_putchar(buffer[i]);

                total+=n;
            }

            if(total>=32768)
                term_print("\n[Output truncated]\n");

            call3(6,fd,0,0);
        }

        storage_unlink(
            "/tmp/kimdeck-terminal.out");

        if(result<0 || status!=0)
            term_print("\n[Command failed]\n");
    }

    if(term_column)
        term_newline();

    term_length=0;
    term_command[0]=0;
    term_scroll=0;
}

/* Draw terminal interface */

static void term_draw(void)
{
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,
        "KIMDECK | Terminal",KD_ACCENT);

    rect(390,5,80,28,KD_NAV);
    draw_text(414,11,"HOME",KD_WHITE);

    int start=term_count-TERM_ROWS-term_scroll;

    if(start<0)
        start=0;

    for(int row=0;row<TERM_ROWS;row++){

        int index=start+row;

        if(index>=term_count)
            break;

        draw_text(
            12,43+row*16,
            term_lines[index],
            KD_TEXT);
    }

    rect(8,207,464,25,KD_INSET);

    draw_text(12,211,"/ # ",KD_ACCENT);

    int offset=term_length>50 ?
        term_length-50 : 0;

    draw_text(
        44,211,
        term_command+offset,
        KD_WHITE);

    rect(
        44+(term_length-offset)*8,
        212,2,15,KD_ACCENT);

    const char *buttons[4]={
        "CLEAR","UP","DOWN","RUN"
    };

    for(int i=0;i<4;i++){

        int x=12+i*116;

        rect(x,237,108,27,
            i==3?KD_NAV:KD_PANEL);

        outline(x,237,108,27,KD_CONTROL_BORDER);

        int len=file_len(buttons[i]);

        draw_text(
            x+(108-len*8)/2,
            242,buttons[i],KD_WHITE);
    }
}

/* Keyboard command entry */

static void term_key(int code,char character)
{
    if(code==28){

        term_run();

    } else if(code==14){

        if(term_length>0)
            term_command[--term_length]=0;

    } else if(code==103){

        file_copy(
            term_command,
            term_previous,
            TERM_CMD_MAX);

        term_length=file_len(term_command);

    } else if(code==108){

        term_length=0;
        term_command[0]=0;

    } else if(character>=32 &&
              character<=126){

        if(term_length<TERM_CMD_MAX-1){

            term_command[term_length++]=
                character;

            term_command[term_length]=0;
        }
    }

    term_draw();
}

/* Touchscreen controls */

static int term_touch(int x,int y)
{
    if(x>=390 && x<470 &&
       y>=5 && y<33)
        return 1;

    if(y>=237 && y<264){

        if(x>=12 && x<120)
            term_clear();

        else if(x>=128 && x<236){

            if(term_scroll+TERM_ROWS<term_count)
                term_scroll++;

        } else if(x>=244 && x<352){

            if(term_scroll>0)
                term_scroll--;

        } else if(x>=360 && x<468){

            term_run();
        }

        term_draw();
    }

    return 0;
}

#endif
