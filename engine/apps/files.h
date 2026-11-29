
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
static int file_reader_mode = 0;
static int file_truncated = 0;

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


/* Case-insensitive filename comparison */

static int file_lower(int c)
{
    if(c>='A' && c<='Z')
        return c+32;

    return c;
}

static int file_compare(
    const char *a,const char *b)
{
    while(*a && *b){

        int x=file_lower((unsigned char)*a);
        int y=file_lower((unsigned char)*b);

        if(x!=y)
            return x-y;

        a++;
        b++;
    }

    return (unsigned char)*a-
           (unsigned char)*b;
}

/* Supported Reader formats */

static int file_readable(const char *name)
{
    int n=file_len(name);

    return n>=4 &&
        file_compare(name+n-4,".txt")==0;
}


/* Recognize KimDeck-generated notes */


static int file_note_char(int c)
{
    return (c>='a' && c<='z') ||
           (c>='A' && c<='Z') ||
           (c>='0' && c<='9') ||
           c==' ' || c=='-' || c=='_';
}

static int file_note_name(const char *name)
{
    int n=file_len(name);

    if(n<5 || n>36 || !file_readable(name))
        return 0;

    if(name[0]==' ' || name[n-5]==' ')
        return 0;

    for(int i=0;i<n-4;i++)
        if(!file_note_char(name[i]))
            return 0;

    return 1;
}

/* Insert directories first, then files A-Z */

static void file_insert_entry(
    const char *name,unsigned char type)
{
    int pos=0;

    while(pos<file_count){

        int a=(type==4);
        int b=(file_types[pos]==4);

        if(a>b)
            break;

        if(a==b &&
           file_compare(name,file_names[pos])<0)
            break;

        pos++;
    }

    if(file_count<FILE_MAX)
        file_count++;
    else
        file_truncated=1;

    if(pos>=FILE_MAX)
        return;

    for(int i=file_count-1;i>pos;i--){

        file_copy(file_names[i],
                  file_names[i-1],FILE_NAME);

        file_types[i]=file_types[i-1];
    }

    file_copy(file_names[pos],name,FILE_NAME);
    file_types[pos]=type;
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
    file_truncated=0;

    int fd=call3(5,(int)file_path,0,0);

    if(fd<0){
        file_error=1;
        return;
    }

    while(1){

        int n=file_getdents(
            fd,dir_buffer,sizeof(dir_buffer));

        if(n<0){
            file_error=1;
            break;
        }

        if(n==0) break;

        int pos=0;

        while(pos+20<=n){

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

            if(name[0]!='.' &&
               (file_reader_mode==0 ||
                (file_reader_mode==1 &&
                 (type==4 ||
                  (type==8 && file_readable(name)))) ||
                (file_reader_mode==2 &&
                 type==8 && file_note_name(name)))){

                file_insert_entry(name,type);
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
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,
        file_reader_mode?
        "KIMDECK | Reader":
        "KIMDECK | Files",KD_ACCENT);

    if(file_truncated)
        draw_text(300,11,"128 MAX",KD_WARNING);

    rect(390,5,80,28,KD_NAV);
    draw_text(414,11,"HOME",KD_WHITE);

    char path_display[57];

    file_copy(path_display,file_path,57);
    draw_text(12,40,path_display,KD_MUTED);

    if(file_error)
        draw_text(12,65,
            "Directory read error",KD_ERROR_TEXT);

    else if(file_count==0)
        draw_text(12,65,
            file_reader_mode?
            "No readable documents":
            "Empty directory",KD_MUTED);

    for(int row=0;row<FILE_ROWS;row++){

        int index=file_offset+row;

        if(index>=file_count) break;

        int y=62+row*27;

        rect(12,y,456,24,
            index==file_selected ?
            KD_NAV : KD_PANEL);

        draw_text(20,y+4,
            file_types[index]==4 ?
            "[D]" : "[F]",
            file_types[index]==4 ?
            KD_WARNING : KD_MUTED);

        char label[51];

        file_copy(label,file_names[index],51);

        draw_text(52,y+4,label,KD_WHITE);
    }

    const char *controls[4]={
        "BACK","UP","DOWN","OPEN"
    };

    for(int i=0;i<4;i++){
        int x=12+i*116;

        rect(x,233,108,30,KD_PANEL);
        outline(x,233,108,30,KD_CONTROL_BORDER);

        int len=file_len(controls[i]);

        draw_text(x+(108-len*8)/2,
                  240,controls[i],KD_WHITE);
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
