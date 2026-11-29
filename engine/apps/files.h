
#ifndef KIMDECK_FILES_H
#define KIMDECK_FILES_H

#define FILE_MAX 128
#define FILE_NAME 256
#define FILE_PATH 1024
#define FILE_ROWS 6

static char file_names[FILE_MAX][FILE_NAME];
static unsigned char file_types[FILE_MAX];

static char file_path[FILE_PATH] = "/tmp/sdcard";
static unsigned char dir_buffer[4096];

static int file_count = 0;
static int file_offset = 0;
static int file_selected = -1;
static int file_error = 0;

static int file_len(const char *s)
{
    int n=0;
    while(s[n]) n++;
    return n;
}

static void file_copy(char *dst,const char *src,int max)
{
    int i=0;

    while(src[i] && i<max-1){
        dst[i]=src[i];
        i++;
    }

    dst[i]=0;
}

/* ARM OABI getdents64 */

static int file_getdents(int fd,void *buf,int size)
{
    register int r0 asm("r0")=fd;
    register int r1 asm("r1")=(int)buf;
    register int r2 asm("r2")=size;

    asm volatile("swi 0x9000d9"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    return r0;
}

/* Read directory contents */

static void file_scan(void)
{
    file_count=0;
    file_offset=0;
    file_selected=-1;
    file_error=0;

    int fd=call3(5,(int)file_path,0,0);

    if(fd<0){
        file_error=1;
        return;
    }

    while(file_count<FILE_MAX){

        int n=file_getdents(
            fd,dir_buffer,sizeof(dir_buffer));

        if(n<0){
            file_error=1;
            break;
        }

        if(n==0) break;

        int pos=0;

        while(pos+20<=n &&
              file_count<FILE_MAX){

            unsigned char *entry=
                dir_buffer+pos;

            int length=
                entry[16] | (entry[17]<<8);

            if(length<20 || pos+length>n){
                file_error=1;
                break;
            }

            unsigned char type=entry[18];
            char *name=(char *)(entry+19);

            if(name[0]!='.'){

                file_copy(
                    file_names[file_count],
                    name,FILE_NAME);

                file_types[file_count]=type;
                file_count++;
            }

            pos+=length;
        }

        if(file_error) break;
    }

    call3(6,fd,0,0);
}

/* Navigate into a directory */

static void file_enter(int index)
{
    if(index<0 || index>=file_count)
        return;

    if(file_types[index]!=4)
        return;

    int len=file_len(file_path);
    int extra=file_len(file_names[index]);

    if(len+extra+2>FILE_PATH)
        return;

    file_path[len++]='/';

    file_copy(
        file_path+len,
        file_names[index],
        FILE_PATH-len);

    file_scan();
}

/* Navigate to parent directory */

static void file_parent(void)
{
    int len=file_len(file_path);

    if(len<=11) return;

    while(len>11 && file_path[len]!='/')
        len--;

    file_path[len]=0;

    file_scan();
}

static void file_reset(void)
{
    file_copy(file_path,"/tmp/sdcard",FILE_PATH);
    file_scan();
}

/* Draw file browser */

static void file_draw(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,"KIMDECK | Files",0x44e5c1);

    rect(390,5,80,28,0x3c5f8c);
    draw_text(414,11,"HOME",0xffffff);

    char path_display[57];

    file_copy(path_display,file_path,57);
    draw_text(12,40,path_display,0xaab9c8);

    if(file_error)
        draw_text(12,65,
            "Directory read error",0xff7777);

    else if(file_count==0)
        draw_text(12,65,
            "Empty directory",0xaab9c8);

    for(int row=0;row<FILE_ROWS;row++){

        int index=file_offset+row;

        if(index>=file_count) break;

        int y=62+row*27;

        rect(12,y,456,24,
            index==file_selected ?
            0x3c5f8c : 0x232c36);

        draw_text(20,y+4,
            file_types[index]==4 ?
            "[D]" : "[F]",
            file_types[index]==4 ?
            0xe7c36c : 0xaab9c8);

        char label[51];

        file_copy(label,file_names[index],51);

        draw_text(52,y+4,label,0xffffff);
    }

    const char *controls[4]={
        "BACK","UP","DOWN","OPEN"
    };

    for(int i=0;i<4;i++){
        int x=12+i*116;

        rect(x,233,108,30,0x232c36);
        outline(x,233,108,30,0x5a6e82);

        int len=file_len(controls[i]);

        draw_text(x+(108-len*8)/2,
                  240,controls[i],0xffffff);
    }
}

/* Process touch input */

static int file_touch(int x,int y)
{
    if(x>=390 && x<470 && y>=5 && y<33)
        return 1;

    if(x>=12 && x<468 &&
       y>=62 && y<224){

        for(int row=0;row<FILE_ROWS;row++){

            int top=62+row*27;

            if(y>=top && y<top+24){

                int index=file_offset+row;

                if(index<file_count)
                    file_selected=index;

                break;
            }
        }
    }

    if(y>=233 && y<263){

        if(x>=12 && x<120){
            file_parent();
        }

        else if(x>=128 && x<236){
            if(file_offset>0)
                file_offset--;
        }

        else if(x>=244 && x<352){
            if(file_offset+FILE_ROWS<file_count)
                file_offset++;
        }

        else if(x>=360 && x<468){
            file_enter(file_selected);
        }
    }

    file_draw();
    return 0;
}

#endif
