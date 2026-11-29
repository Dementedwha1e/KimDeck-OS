
#ifndef KIMDECK_MINESWEEPER_H
#define KIMDECK_MINESWEEPER_H

#define MS_W 10
#define MS_H 8
#define MS_MINES 12
#define MS_CELL 26
#define MS_X 110
#define MS_Y 48

static unsigned char ms_mines[80];
static unsigned char ms_open[80];
static unsigned char ms_flags[80];

static unsigned int ms_seed=123456789;
static int ms_mode=0;
static int ms_status=0;
static int ms_started=0;
static u32 ms_start_time=0;
static int ms_elapsed=0;

static unsigned int ms_random(void)
{
    ms_seed ^= ms_seed << 13;
    ms_seed ^= ms_seed >> 17;
    ms_seed ^= ms_seed << 5;

    return ms_seed;
}

static void ms_reset(void)
{
    for(int i=0;i<80;i++){
        ms_mines[i]=0;
        ms_open[i]=0;
        ms_flags[i]=0;
    }

    ms_mode=0;
    ms_status=0;
    ms_started=0;
    ms_start_time=0;
    ms_elapsed=0;
}

/* Place mines after the first touch */

static void ms_generate(int safe)
{
    int placed=0;

    ms_seed ^= safe+1;

    while(placed<MS_MINES){

        int index=ms_random() & 127;

        if(index>=80 || index==safe)
            continue;

        if(!ms_mines[index]){
            ms_mines[index]=1;
            placed++;
        }
    }

    ms_started=1;
    ms_start_time=clock_ms();
}

/* Count surrounding mines */

static int ms_count(int index)
{
    int x=index;
    int y=0;

    while(x>=MS_W){
        x-=MS_W;
        y++;
    }

    int total=0;

    for(int dy=-1;dy<=1;dy++){
        for(int dx=-1;dx<=1;dx++){

            int nx=x+dx;
            int ny=y+dy;

            if(nx>=0 && nx<MS_W &&
               ny>=0 && ny<MS_H)
                total+=ms_mines[ny*MS_W+nx];
        }
    }

    return total;
}

/* Reveal connected empty squares */

static void ms_reveal(int index)
{
    if(ms_flags[index] || ms_open[index])
        return;

    if(ms_mines[index]){
        ms_status=-1;
        ms_elapsed=0;

        u32 elapsed=clock_ms()-ms_start_time;

        while(elapsed>=1000){
            elapsed-=1000;
            ms_elapsed++;
        }

        records_minesweeper(0,ms_elapsed);
        return;
    }

    ms_open[index]=1;

    int changed=1;

    while(changed){

        changed=0;

        for(int y=0;y<MS_H;y++){
            for(int x=0;x<MS_W;x++){

                int i=y*MS_W+x;

                if(!ms_open[i] || ms_count(i))
                    continue;

                for(int dy=-1;dy<=1;dy++){
                    for(int dx=-1;dx<=1;dx++){

                        int nx=x+dx;
                        int ny=y+dy;

                        if(nx<0 || nx>=MS_W ||
                           ny<0 || ny>=MS_H)
                            continue;

                        int j=ny*MS_W+nx;

                        if(!ms_open[j] &&
                           !ms_flags[j] &&
                           !ms_mines[j]){

                            ms_open[j]=1;
                            changed=1;
                        }
                    }
                }
            }
        }
    }

    int revealed=0;

    for(int i=0;i<80;i++)
        revealed+=ms_open[i];

    if(revealed==80-MS_MINES){

        ms_status=1;
        ms_elapsed=0;

        u32 elapsed=clock_ms()-ms_start_time;

        while(elapsed>=1000){
            elapsed-=1000;
            ms_elapsed++;
        }

        records_minesweeper(1,ms_elapsed);
    }
}

/* Draw Minesweeper */

static void ms_draw(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,
        "KIMDECK | Minesweeper",0x44e5c1);

    rect(390,5,80,28,0x3c5f8c);
    draw_text(414,11,"HOME",0xffffff);

    rect(8,50,94,34,0x232c36);
    outline(8,50,94,34,0x5a6e82);
    draw_text(18,59,"RESET",0xffffff);

    rect(8,96,94,34,
        ms_mode ? 0x633838 : 0x232c36);

    outline(8,96,94,34,0x5a6e82);
    draw_text(18,105,"FLAG",0xffffff);

    draw_text(12,145,"12 Mines",0xaab9c8);

    if(ms_mode)
        draw_text(12,169,"Flag mode",0xe7c36c);
    else
        draw_text(12,169,"Dig mode",0x44e5c1);

    if(ms_status==1)
        draw_text(12,211,"YOU WIN!",0x44e5c1);

    if(ms_status==-1)
        draw_text(12,211,"BOOM!",0xff7777);

    for(int y=0;y<MS_H;y++){
        for(int x=0;x<MS_W;x++){

            int i=y*MS_W+x;

            int bx=MS_X+x*MS_CELL;
            int by=MS_Y+y*MS_CELL;

            u32 color=0x354454;

            if(ms_open[i])
                color=0x192027;

            if(ms_status==-1 && ms_mines[i])
                color=0x633838;

            rect(bx,by,25,25,color);
            outline(bx,by,25,25,0x5a6e82);

            if(ms_status==-1 && ms_mines[i]){

                draw_char(
                    bx+9,by+4,'*',0xff7777);

            } else if(ms_flags[i]){

                draw_char(
                    bx+9,by+4,'F',0xe7c36c);

            } else if(ms_open[i]){

                int count=ms_count(i);

                if(count){

                    u32 colors[9]={
                        0xffffff,
                        0x77aaff,
                        0x44e5c1,
                        0xff7777,
                        0xe7c36c,
                        0xdd99ff,
                        0xffffff,
                        0xffffff,
                        0xffffff
                    };

                    draw_char(
                        bx+9,by+4,
                        '0'+count,colors[count]);
                }
            }
        }
    }
}

/* Return 1 when HOME is pressed */

static int ms_touch(int x,int y)
{
    if(x>=390 && x<470 &&
       y>=5 && y<33)
        return 1;

    if(x>=8 && x<102){

        if(y>=50 && y<84)
            ms_reset();

        if(y>=96 && y<130)
            ms_mode=!ms_mode;

        ms_draw();
        return 0;
    }

    if(ms_status!=0)
        return 0;

    for(int row=0;row<MS_H;row++){
        for(int col=0;col<MS_W;col++){

            int bx=MS_X+col*MS_CELL;
            int by=MS_Y+row*MS_CELL;

            if(x>=bx && x<bx+25 &&
               y>=by && y<by+25){

                int index=row*MS_W+col;

                if(ms_mode){

                    if(!ms_open[index])
                        ms_flags[index]=
                            !ms_flags[index];

                } else if(!ms_flags[index]){

                    if(!ms_started)
                        ms_generate(index);

                    ms_reveal(index);
                }

                ms_draw();
                return 0;
            }
        }
    }

    return 0;
}

#endif
