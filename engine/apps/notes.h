
#ifndef KIMDECK_NOTES_H
#define KIMDECK_NOTES_H

#define NOTE_MAX 8192
#define NOTE_DIR "/tmp/sdcard/Documents/Notes"
#define NOTE_ROOT NOTE_DIR "/"
#define NOTE_PREFIX (sizeof(NOTE_ROOT)-1)
#define NOTE_COLS 56
#define NOTE_ROWS 10

static char note_text[NOTE_MAX];
static char note_path[128];

static int note_length=0;
static int note_cursor=0;
static int note_dirty=0;
static int note_status=0;
static int note_scroll=0;

static int note_mode=0;
static int note_list_error=0;
static int note_delete_from=0;

static char note_rename_name[33];
static const char *note_rename_error=0;

static char note_delete_path[128];
static char note_load_buffer[NOTE_MAX];

static int storage_unlink(const char *path);
static int storage_rename(
    const char *oldpath,const char *newpath);

static void note_new(void)
{
    note_mode=0;
    note_list_error=0;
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
        char path[]=NOTE_ROOT "note000.txt";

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

            path[NOTE_PREFIX+4]='0'+hundreds;
            path[NOTE_PREFIX+5]='0'+tens;
            path[NOTE_PREFIX+6]='0'+n;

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


/* Saved note browser */

static void note_browse(void)
{
    file_reader_mode=2;

    file_copy(file_path,
        NOTE_DIR,FILE_PATH);

    file_scan();

    note_mode=1;
    note_list_error=0;
}

static int note_build_path(
    const char *name,char *path)
{
    if(!file_note_name(name))
        return -1;

    file_copy(path,NOTE_ROOT,128);

    int n=file_len(path);

    file_copy(path+n,name,128-n);

    return 0;
}

/* Load without losing the current document on failure */

static int note_load_saved(const char *name)
{
    char path[128];

    if(note_build_path(name,path)<0)
        return -1;

    int fd=call3(5,(int)path,0,0);

    if(fd<0)
        return -1;

    int total=0;

    while(total<NOTE_MAX-1){

        int n=call3(
            3,fd,
            (int)(note_load_buffer+total),
            NOTE_MAX-1-total);

        if(n<0){
            call3(6,fd,0,0);
            return -1;
        }

        if(n==0)
            break;

        total+=n;
    }

    char extra;
    int end=call3(3,fd,(int)&extra,1);

    call3(6,fd,0,0);

    if(end!=0)
        return -1;

    for(int i=0;i<total;i++){

        unsigned char c=note_load_buffer[i];

        if(c!='\n' && (c<32 || c>126))
            return -1;
    }

    note_new();

    for(int i=0;i<total;i++)
        note_text[i]=note_load_buffer[i];

    note_text[total]=0;
    note_length=total;

    file_copy(note_path,path,128);

    note_status=1;

    return 0;
}

static void note_button(
    int x,int y,int w,int h,
    const char *label,u32 color)
{
    rect(x,y,w,h,color);
    outline(x,y,w,h,KD_CONTROL_BORDER);

    draw_text(
        x+(w-file_len(label)*8)/2,
        y+(h-16)/2,
        label,KD_WHITE);
}

static void note_list_draw(void)
{
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,
        "KIMDECK | Saved Notes",KD_ACCENT);

    note_button(
        390,5,80,28,"BACK",KD_PANEL);

    if(note_list_error)
        draw_text(12,42,
            "Unable to open note",KD_ERROR);
    else if(file_truncated)
        draw_text(12,42,
            "128 notes maximum",KD_WARNING);
    else if(file_error)
        draw_text(12,42,
            "Directory read error",KD_ERROR);
    else
        draw_text(12,42,
            "/Documents/Notes",KD_MUTED);

    if(!file_count && !file_error)
        draw_text(12,75,
            "No saved notes",KD_MUTED);

    for(int row=0;row<FILE_ROWS;row++){

        int index=file_offset+row;

        if(index>=file_count)
            break;

        int y=62+row*27;

        rect(12,y,456,24,
            index==file_selected?
            KD_NAV:KD_PANEL);

        draw_text(24,y+4,
            file_names[index],KD_WHITE);
    }

    note_button(12,233,108,30,
        "UP",KD_PANEL);

    note_button(128,233,108,30,
        "DOWN",KD_PANEL);

    note_button(244,233,108,30,
        "OPEN",KD_NAV);

    note_button(360,233,108,30,
        "DELETE",KD_DANGER);
}

static void note_begin_delete(const char *name)
{
    if(note_build_path(
        name,note_delete_path)<0)
        return;

    note_delete_from=note_mode;
    note_list_error=0;
    note_mode=2;
}

static void note_confirm_draw(void)
{
    rect(0,0,480,272,KD_BG);

    rect(30,40,420,192,KD_HEADER);
    outline(30,40,420,192,KD_ERROR);

    draw_text(192,60,
        "DELETE NOTE?",KD_ERROR);

    const char *name=note_delete_path+NOTE_PREFIX;

    draw_text(
        (480-file_len(name)*8)/2,
        96,name,KD_WHITE);

    draw_text(152,125,
        "This cannot be undone.",KD_MUTED);

    if(note_list_error)
        draw_text(188,148,
            "Delete failed",KD_ERROR);
    else if(note_dirty &&
            file_compare(note_path,
                         note_delete_path)==0)
        draw_text(112,148,
            "Unsaved edits will be lost.",KD_WARNING);

    note_button(
        48,176,182,36,
        "CANCEL",KD_PANEL);

    note_button(
        250,176,182,36,
        "DELETE",KD_DANGER);
}

static void note_delete_selected(void)
{
    if(storage_unlink(note_delete_path)<0){

        note_list_error=1;
        return;
    }

    /* Flush deletion to the SD card */

    register int r0 asm("r0")=0;

    asm volatile("swi 0x900024"
        : "+r"(r0)
        :
        : "memory","cc");

    /* Never autosave a deleted document */

    if(file_compare(
        note_path,note_delete_path)==0){

        note_new();
    }

    note_delete_path[0]=0;

    note_browse();
}


/* Filename editing */

static void note_begin_rename(void)
{
    note_rename_error=0;
    note_rename_name[0]=0;

    if(note_path[0]){

        const char *name=
            note_path+NOTE_PREFIX;

        int n=file_len(name)-4;

        if(n>32)n=32;

        for(int i=0;i<n;i++)
            note_rename_name[i]=name[i];

        note_rename_name[n]=0;
    }

    note_mode=3;
}

static void note_rename_accept(void)
{
    char name[37];
    char path[128];

    file_copy(name,note_rename_name,37);

    int n=file_len(name);

    file_copy(name+n,".txt",37-n);

    if(note_build_path(name,path)<0){
        note_rename_error="Invalid filename";
        return;
    }

    if(note_path[0] &&
       file_compare(note_path,path)==0){

        int i=0;

        while(note_path[i] &&
              note_path[i]==path[i])
            i++;

        if(note_path[i]!=path[i]){
            note_rename_error="Use a different name";
            return;
        }

        note_mode=0;
        return;
    }

    /* Reserve destination without overwriting */

    int fd=call3(5,(int)path,0xc1,0644);

    if(fd<0){
        note_rename_error=
            fd==-17?"Name already exists":
                    "Unable to create file";
        return;
    }

    if(call3(6,fd,0,0)<0){
        storage_unlink(path);
        note_rename_error="Storage error";
        return;
    }

    if(note_path[0]){

        if(storage_rename(note_path,path)<0){

            storage_unlink(path);

            note_rename_error="Rename failed";
            return;
        }

        file_copy(note_path,path,128);

    } else {

        /* First save with a custom name */

        file_copy(note_path,path,128);

        if(note_save()<0){

            storage_unlink(path);
            note_path[0]=0;

            note_rename_error="Save failed";
            return;
        }
    }

    asm volatile("swi 0x900024"
        :
        :
        : "r0","memory","cc");

    note_rename_error=0;
    note_mode=0;
}

static void note_rename_draw(void)
{
    rect(0,0,480,272,KD_BG);
    rect(30,40,420,192,KD_HEADER);
    outline(30,40,420,192,KD_ACCENT);

    draw_text(160,60,
        "RENAME NOTE",KD_ACCENT);

    rect(48,96,384,30,KD_INSET);
    outline(48,96,384,30,KD_CONTROL_BORDER);

    draw_text(56,103,
        note_rename_name,KD_WHITE);

    draw_text(390,103,
        ".txt",KD_MUTED);

    rect(56+file_len(note_rename_name)*8,
        103,2,16,KD_ACCENT);

    if(note_rename_error)
        draw_text(56,136,
            note_rename_error,KD_ERROR);
    else
        draw_text(56,136,
            "CLEAR: Erase | ENTER: Save",
            KD_MUTED);

    note_button(48,176,182,36,
        "CANCEL",KD_PANEL);

    note_button(250,176,182,36,
        "RENAME",KD_NAV);
}

/* Draw Notes interface */

static void note_draw(void)
{
    if(note_mode==3){
        note_rename_draw();
        return;
    }
    if(note_mode==1){
        note_list_draw();
        return;
    }

    if(note_mode==2){
        note_confirm_draw();
        return;
    }
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,"KIMDECK | Notes",KD_ACCENT);

    rect(390,5,80,28,KD_NAV);
    draw_text(414,11,"HOME",KD_WHITE);

    rect(8,63,464,166,KD_INSET);

    rect(8,39,464,22,KD_PANEL);

    if(note_path[0])
        draw_text(12,42,note_path+NOTE_PREFIX,KD_ACCENT);
    else
        draw_text(12,42,"Untitled note",KD_ACCENT);

    draw_text(408,42,"EDIT",KD_MUTED);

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
                    c,KD_TEXT);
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
        2,16,KD_ACCENT);


    note_button(12,237,80,27,
        "NEW",KD_PANEL);

    note_button(98,237,80,27,
        "OPEN",KD_PANEL);

    note_button(184,237,80,27,
        "SAVE",KD_NAV);

    note_button(270,237,80,27,
        "DELETE",note_path[0]?
        KD_DANGER:KD_PANEL);

    if(note_status==1)
        draw_text(360,242,"Saved",KD_ACCENT);
    else if(note_status==-1)
        draw_text(360,242,"Save failed",KD_ERROR_TEXT);
    else if(note_dirty)
        draw_text(360,242,"Unsaved",KD_WARNING);
    else
        draw_text(360,242,"Ready",KD_MUTED);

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
    if(note_mode==3){

        if(y>=176 && y<212){

            if(x>=48 && x<230)
                note_mode=0;

            else if(x>=250 && x<432)
                note_rename_accept();

            note_draw();
        }

        return 0;
    }
    /* Deletion confirmation */

    if(note_mode==2){

        if(y>=176 && y<212){

            if(x>=48 && x<230){

                note_mode=note_delete_from;
                note_list_error=0;
                note_delete_path[0]=0;

            } else if(x>=250 && x<432){

                note_delete_selected();
            }

            note_draw();
        }

        return 0;
    }

    /* Saved notes browser */

    if(note_mode==1){

        if(x>=390 && x<470 &&
           y>=5 && y<33){

            note_mode=0;
            note_draw();
            return 0;
        }

        for(int row=0;row<FILE_ROWS;row++){

            int top=62+row*27;
            int index=file_offset+row;

            if(x>=12 && x<468 &&
               y>=top && y<top+24 &&
               index<file_count){

                file_selected=index;
                note_list_error=0;
                break;
            }
        }

        if(y>=233 && y<263){

            if(x>=12 && x<120){

                if(file_offset>0)
                    file_offset--;

            } else if(x>=128 && x<236){

                if(file_offset+FILE_ROWS<file_count)
                    file_offset++;

            } else if(file_selected>=0 &&
                      file_selected<file_count){

                const char *name=
                    file_names[file_selected];

                if(x>=244 && x<352){

                    if(note_load_saved(name)<0)
                        note_list_error=1;

                } else if(x>=360 && x<468){

                    note_begin_delete(name);
                }
            }
        }

        note_draw();
        return 0;
    }

    /* Tap filename to rename */

    if(x>=8 && x<472 &&
       y>=39 && y<61){

        note_begin_rename();
        note_draw();
        return 0;
    }

    /* Document editor */

    if(x>=390 && x<470 && y>=5 && y<33){

        if(note_dirty && note_save()<0){
            note_draw();
            return 0;
        }

        return 1;
    }

    if(y>=237 && y<264){

        if(x>=12 && x<92){

            if(!note_dirty || note_save()==0)
                note_new();

        } else if(x>=98 && x<178){

            if(!note_dirty || note_save()==0)
                note_browse();

        } else if(x>=184 && x<264){

            note_save();

        } else if(x>=270 && x<350){

            if(note_path[0])
                note_begin_delete(note_path+NOTE_PREFIX);
        }

        note_draw();
    }

    return 0;
}

#endif
