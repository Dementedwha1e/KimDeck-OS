
#ifndef KIMDECK_NOTES_H
#define KIMDECK_NOTES_H

#define NOTE_MAX 8192
#define NOTE_COLS 56
#define NOTE_ROWS 10

static char note_text[NOTE_MAX];
static char note_path[128];

static int note_length=0;
static int note_cursor=0;
static int note_dirty=0;
static int note_status=0;
static int note_scroll=0;

static void note_new(void)
{
    note_length=0;
    note_cursor=0;
    note_text[0]=0;
    note_dirty=0;
    note_status=0;
    note_scroll=0;
    note_path[0]=0;
}

/* Insert character at cursor */

static void note_insert(char c)
{
    if(note_length>=NOTE_MAX-1)
        return;

    for(int i=note_length;i>note_cursor;i--)
        note_text[i]=note_text[i-1];

    note_text[note_cursor++]=c;
    note_length++;
    note_text[note_length]=0;

    note_dirty=1;
    note_status=0;
}

/* Delete character before cursor */

static void note_backspace(void)
{
    if(note_cursor<=0)
        return;

    note_cursor--;

    for(int i=note_cursor;i<note_length;i++)
        note_text[i]=note_text[i+1];

    note_length--;
    note_dirty=1;
    note_status=0;
}

/* Calculate cursor position */

static void note_position(int *row,int *col)
{
    *row=0;
    *col=0;

    for(int i=0;i<note_cursor;i++){

        if(note_text[i]=='\n'){
            (*row)++;
            *col=0;
        } else {
            (*col)++;

            if(*col>=NOTE_COLS){
                (*row)++;
                *col=0;
            }
        }
    }
}

/* Save note without overwriting existing files */

static int note_save(void)
{
    int fd=-1;

    if(note_path[0]){
        fd=call3(
            5,(int)note_path,0x201,0);
    } else {
        char path[]="/tmp/sdcard/notes/note000.txt";

        for(int i=1;i<=999;i++){

            int n=i;
            int hundreds=0;
            int tens=0;

            while(n>=100){
                n-=100;
                hundreds++;
            }

            while(n>=10){
                n-=10;
                tens++;
            }

            path[22]='0'+hundreds;
            path[23]='0'+tens;
            path[24]='0'+n;

            /* O_WRONLY | O_CREAT | O_EXCL */

            fd=call3(5,(int)path,0xc1,0644);

            if(fd>=0){
                file_copy(note_path,path,128);
                break;
            }

            if(fd!=-17)
                break;
        }
    }

    if(fd<0){
        note_status=-1;
        return -1;
    }

    int written=0;

    while(written<note_length){

        int n=call3(
            4,fd,
            (int)(note_text+written),
            note_length-written);

        if(n<=0){
            call3(6,fd,0,0);
            note_status=-1;
            return -1;
        }

        written+=n;
    }

    /* ARM OABI fsync */

    register int r0 asm("r0")=fd;

    asm volatile("swi 0x900076"
        : "+r"(r0)
        :
        : "memory","cc");

    int result=r0;
    call3(6,fd,0,0);

    if(result<0){
        note_status=-1;
        return -1;
    }

    note_dirty=0;
    note_status=1;

    return 0;
}

/* Draw Notes interface */

static void note_draw(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,"KIMDECK | Notes",0x44e5c1);

    rect(390,5,80,28,0x3c5f8c);
    draw_text(414,11,"HOME",0xffffff);

    rect(8,63,464,166,0x192027);

    if(note_path[0])
        draw_text(12,42,note_path+18,0xaab9c8);
    else
        draw_text(12,42,"Untitled note",0xaab9c8);

    int cursor_row,cursor_col;

    note_position(&cursor_row,&cursor_col);

    if(cursor_row<note_scroll)
        note_scroll=cursor_row;

    if(cursor_row>=note_scroll+NOTE_ROWS)
        note_scroll=cursor_row-NOTE_ROWS+1;

    int row=0;
    int col=0;

    for(int i=0;i<note_length;i++){

        char c=note_text[i];

        if(c=='\n'){
            row++;
            col=0;
        } else {

            if(row>=note_scroll &&
               row<note_scroll+NOTE_ROWS){

                draw_char(
                    16+col*8,
                    65+(row-note_scroll)*16,
                    c,0xe4e8ed);
            }

            col++;

            if(col>=NOTE_COLS){
                col=0;
                row++;
            }
        }

        if(row>=note_scroll+NOTE_ROWS)
            break;
    }

    rect(
        16+cursor_col*8,
        65+(cursor_row-note_scroll)*16,
        2,16,0x44e5c1);

    rect(12,237,100,27,0x232c36);
    outline(12,237,100,27,0x5a6e82);
    draw_text(50,242,"NEW",0xffffff);

    rect(120,237,100,27,0x235c53);
    outline(120,237,100,27,0x5a6e82);
    draw_text(154,242,"SAVE",0xffffff);

    if(note_status==1)
        draw_text(238,242,"Saved",0x44e5c1);
    else if(note_status==-1)
        draw_text(238,242,"Save failed",0xff7777);
    else if(note_dirty)
        draw_text(238,242,"Unsaved",0xe7c36c);
    else
        draw_text(238,242,"Ready",0xaab9c8);
}

/* Temporary test document */

static void note_test(void)
{
    note_new();

    const char *s=
        "Welcome to KimDeck Notes.\n"
        "\n"
        "Native text editor test.\n"
        "Written on the original hardware.\n"
        "\n"
        "Version 0.7.3";

    while(*s)
        note_insert(*s++);

    note_draw();
}

/* Touchscreen controls */

static int note_touch(int x,int y)
{
    if(x>=390 && x<470 && y>=5 && y<33){

        if(note_dirty){
            note_save();

            if(note_dirty){
                note_draw();
                return 0;
            }
        }

        return 1;
    }

    if(y>=237 && y<264){

        if(x>=12 && x<112){

            if(note_dirty)
                note_save();

            if(!note_dirty)
                note_new();
        }

        if(x>=120 && x<220)
            note_save();

        note_draw();
    }

    return 0;
}

#endif
