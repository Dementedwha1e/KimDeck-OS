
#ifndef KIMDECK_READER_H
#define KIMDECK_READER_H

#define READER_COLS 56
#define READER_ROWS 10
#define READER_PAGES 4096

static int reader_fd = -1;
static int reader_page = 0;
static int reader_end = 0;
static int reader_error = 0;
static int reader_position = 0;

static int reader_offsets[READER_PAGES];

static char reader_name[57];
static char reader_lines[READER_ROWS][READER_COLS+1];

static unsigned char reader_buffer[512];
static int reader_buffer_pos = 0;
static int reader_buffer_size = 0;

/* ARM OABI lseek */

static int reader_seek(int offset)
{
    register int r0 asm("r0")=reader_fd;
    register int r1 asm("r1")=offset;
    register int r2 asm("r2")=0;

    asm volatile("swi 0x900013"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    return r0;
}

static void reader_close(void)
{
    if(reader_fd>=0)
        call3(6,reader_fd,0,0);

    reader_fd=-1;
}

static int reader_getchar(void)
{
    if(reader_buffer_pos>=reader_buffer_size){

        reader_buffer_size=call3(
            3,reader_fd,
            (int)reader_buffer,512);

        reader_buffer_pos=0;

        if(reader_buffer_size<0){
            reader_error=1;
            return -1;
        }

        if(reader_buffer_size==0)
            return -1;
    }

    reader_position++;

    return reader_buffer[reader_buffer_pos++];
}

/* Read one screen of text */

static void reader_load(void)
{
    reader_end=0;
    reader_error=0;

    for(int i=0;i<READER_ROWS;i++)
        reader_lines[i][0]=0;

    if(reader_seek(reader_offsets[reader_page])<0){
        reader_error=1;
        return;
    }

    reader_position=reader_offsets[reader_page];
    reader_buffer_pos=0;
    reader_buffer_size=0;

    for(int row=0;row<READER_ROWS;row++){

        int col=0;

        while(col<READER_COLS){

            int ch=reader_getchar();

            if(ch<0){
                reader_end=1;
                break;
            }

            if(ch=='\r') continue;
            if(ch=='\n') break;

            if(ch=='\t') ch=' ';

            if(ch<32 || ch>126)
                ch='?';

            reader_lines[row][col++]=ch;
        }

        reader_lines[row][col]=0;

        if(reader_end) break;
    }

    if(reader_page+1<READER_PAGES)
        reader_offsets[reader_page+1]=reader_position;
}

/* Convert page number to text */

static void reader_number(int n,char *out)
{
    int place=1000;
    int started=0;

    while(place>0){

        int digit=0;

        while(n>=place){
            n-=place;
            digit++;
        }

        if(digit || started || place==1){
            *out++='0'+digit;
            started=1;
        }

        if(place==1000)place=100;
        else if(place==100)place=10;
        else if(place==10)place=1;
        else place=0;
    }

    *out=0;
}

/* Draw Reader interface */

static void reader_draw(void)
{
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,"KIMDECK | Reader",KD_ACCENT);

    rect(390,5,80,28,KD_NAV);
    draw_text(414,11,"HOME",KD_WHITE);

    draw_text(12,42,reader_name,KD_MUTED);

    rect(8,63,464,166,KD_INSET);

    if(reader_error){

        draw_text(16,75,
            "Unable to read file",KD_ERROR_TEXT);

    } else {

        for(int row=0;row<READER_ROWS;row++){

            draw_text(
                16,65+row*16,
                reader_lines[row],
                KD_TEXT);
        }
    }

    rect(12,237,100,27,KD_PANEL);
    outline(12,237,100,27,KD_CONTROL_BORDER);
    draw_text(46,242,"BACK",KD_WHITE);

    rect(120,237,80,27,KD_PANEL);
    outline(120,237,80,27,KD_CONTROL_BORDER);
    draw_text(152,242,"UP",KD_WHITE);

    rect(380,237,88,27,KD_PANEL);
    outline(380,237,88,27,KD_CONTROL_BORDER);
    draw_text(408,242,"DOWN",KD_WHITE);

    char number[8];

    reader_number(reader_page+1,number);

    draw_text(218,242,"Page",KD_MUTED);
    draw_text(258,242,number,KD_ACCENT);

    if(reader_end)
        draw_text(310,242,"END",KD_MUTED);
}

/* Open a document */

static int reader_open(
    const char *path,const char *name)
{
    if(!file_readable(name))
        return -1;

    reader_close();

    reader_fd=call3(5,(int)path,0,0);

    if(reader_fd<0)
        return -1;

    file_copy(reader_name,name,57);

    reader_page=0;
    reader_offsets[0]=0;

    reader_load();
    reader_draw();

    return 0;
}

/* Return 1 for HOME, 2 for BACK */

static int reader_touch(int x,int y)
{
    if(x>=390 && x<470 && y>=5 && y<33){
        reader_close();
        return 1;
    }

    if(y>=237 && y<264){

        if(x>=12 && x<112){
            reader_close();
            return 2;
        }

        if(x>=120 && x<200){

            if(reader_page>0){
                reader_page--;
                reader_load();
            }
        }

        if(x>=380 && x<468){

            if(!reader_end && !reader_error &&
               reader_page+1<READER_PAGES){

                reader_page++;
                reader_load();
            }
        }

        reader_draw();
    }

    return 0;
}

#endif
