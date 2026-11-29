
#ifndef KIMDECK_EXTERNAL_H
#define KIMDECK_EXTERNAL_H

#define EXT_ROOT "/tmp/sdcard/KimDeck/games/"
#define EXT_MAX 64
#define EXT_ROWS 6

static char ext_names[EXT_MAX][256];
static unsigned char ext_buffer[4096];

static int ext_count=0;
static int ext_offset=0;
static int ext_selected=-1;
static int ext_status=0;

/* Construct application path */

static void ext_path(char *out,const char *name)
{
    const char *root=EXT_ROOT;

    while(*root)
        *out++=*root++;

    while(*name)
        *out++=*name++;

    *out=0;
}

/* Check ARM ELF compatibility */

static int ext_compatible(const char *name)
{
    char path[320];
    unsigned char header[52];

    ext_path(path,name);

    int fd=call3(5,(int)path,0,0);

    if(fd<0)
        return 0;

    int n=call3(3,fd,(int)header,52);

    call3(6,fd,0,0);

    if(n!=52)
        return 0;

    return header[0]==0x7f &&
           header[1]=='E' &&
           header[2]=='L' &&
           header[3]=='F' &&
           header[4]==1 &&
           header[5]==1 &&
           header[7]==0x61 &&
           header[16]==2 &&
           header[17]==0 &&
           header[18]==40 &&
           header[19]==0 &&
           header[36]==2 &&
           header[37]==0 &&
           header[38]==0 &&
           header[39]==0;
}

/* Discover installed games */

static void ext_scan(void)
{
    ext_count=0;
    ext_offset=0;
    ext_selected=-1;
    ext_status=0;

    int fd=call3(5,(int)EXT_ROOT,0,0);

    if(fd<0){
        ext_status=-1;
        return;
    }

    while(ext_count<EXT_MAX){

        int n=file_getdents(
            fd,ext_buffer,sizeof(ext_buffer));

        if(n<0){
            ext_status=-1;
            break;
        }

        if(n==0)
            break;

        int pos=0;

        while(pos+20<=n &&
              ext_count<EXT_MAX){

            unsigned char *entry=
                ext_buffer+pos;

            int length=
                entry[16] | (entry[17]<<8);

            if(length<20 || pos+length>n)
                break;

            char *name=(char *)(entry+19);

            if(entry[18]==8 &&
               name[0]!='.' &&
               ext_compatible(name)){

                file_copy(
                    ext_names[ext_count],
                    name,256);

                ext_count++;
            }

            pos+=length;
        }
    }

    call3(6,fd,0,0);
}

/* Draw installed games */

static void ext_draw(void)
{
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,
        "KIMDECK | Installed Games",KD_ACCENT);

    rect(390,5,80,28,KD_NAV);
    draw_text(414,11,"BACK",KD_WHITE);

    char count[8];

    reader_number(ext_count,count);

    draw_text(12,40,count,KD_ACCENT);
    draw_text(44,40,"installed games",KD_MUTED);

    if(ext_count==0)
        draw_text(12,85,
            "No compatible games found",KD_MUTED);

    for(int row=0;row<EXT_ROWS;row++){

        int index=ext_offset+row;

        if(index>=ext_count)
            break;

        int y=62+row*27;

        rect(12,y,456,24,
            index==ext_selected?
            KD_NAV:KD_PANEL);

        char label[46];

        file_copy(label,ext_names[index],46);

        draw_text(20,y+4,
            "[GAME]",KD_ACCENT);

        draw_text(84,y+4,
            label,KD_WHITE);
    }

    const char *buttons[4]={
        "REFRESH","UP","DOWN","PLAY"
    };

    for(int i=0;i<4;i++){

        int x=12+i*116;

        rect(x,233,108,30,
            i==3?KD_NAV:KD_PANEL);

        outline(x,233,108,30,KD_CONTROL_BORDER);

        int len=file_len(buttons[i]);

        draw_text(
            x+(108-len*8)/2,
            240,buttons[i],KD_WHITE);
    }

    if(ext_status<0)
        draw_text(270,40,
            "Launch/scan error",KD_ERROR_TEXT);
}

/* Touchscreen navigation */

static int ext_touch(int x,int y)
{
    if(x>=390 && x<470 &&
       y>=5 && y<33)
        return 1;

    for(int row=0;row<EXT_ROWS;row++){

        int top=62+row*27;

        if(x>=12 && x<468 &&
           y>=top && y<top+24){

            int index=ext_offset+row;

            if(index<ext_count)
                ext_selected=index;
        }
    }

    if(y>=233 && y<263){

        if(x>=12 && x<120)
            ext_scan();

        else if(x>=128 && x<236){

            if(ext_offset>0)
                ext_offset--;
        }

        else if(x>=244 && x<352){

            if(ext_offset+EXT_ROWS<ext_count)
                ext_offset++;
        }

        else if(x>=360 && x<468){

            if(ext_selected>=0 &&
               ext_selected<ext_count){

                char path[320];

                ext_path(
                    path,ext_names[ext_selected]);

                logmsg("Launching installed game\n");

                int result=process_run(path);

                ext_status=result==0?0:-1;

                logmsg("Returned from game\n");
            }
        }
    }

    ext_draw();

    return 0;
}

#endif
