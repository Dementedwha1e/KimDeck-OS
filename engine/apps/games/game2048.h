
#ifndef KIMDECK_2048_H
#define KIMDECK_2048_H

static int g2_board[16];
static int g2_score;
static int g2_dead;
static int g2_won;

static u32 g2_seed=2847129;

static u32 g2_random(void)
{
    g2_seed ^= g2_seed<<13;
    g2_seed ^= g2_seed>>17;
    g2_seed ^= g2_seed<<5;

    return g2_seed;
}

/* Spawn a new tile */

static void g2_spawn(void)
{
    int empty=0;

    for(int i=0;i<16;i++)
        if(!g2_board[i]) empty++;

    if(!empty) return;

    while(1){

        int i=g2_random()&15;

        if(!g2_board[i]){

            g2_board[i]=
                (g2_random()&7)==0 ? 4 : 2;

            return;
        }
    }
}

/* Reset game */

static void g2_reset(void)
{
    for(int i=0;i<16;i++)
        g2_board[i]=0;

    g2_score=0;
    g2_dead=0;
    g2_won=0;

    g2_spawn();
    g2_spawn();
}

/* Check available moves */

static int g2_can_move(void)
{
    for(int y=0;y<4;y++){
        for(int x=0;x<4;x++){

            int i=y*4+x;

            if(!g2_board[i])
                return 1;

            if(x<3 &&
               g2_board[i]==g2_board[i+1])
                return 1;

            if(y<3 &&
               g2_board[i]==g2_board[i+4])
                return 1;
        }
    }

    return 0;
}

/* Direction-specific board index */

static int g2_index(int line,int pos,int dir)
{
    switch(dir){

        case 0: return line*4+pos;
        case 1: return line*4+3-pos;
        case 2: return pos*4+line;
        case 3: return (3-pos)*4+line;
    }

    return 0;
}

/* Move and merge tiles */

static void g2_move(int dir)
{
    if(g2_dead) return;

    int changed=0;

    for(int line=0;line<4;line++){

        int values[4]={0,0,0,0};
        int merged[4]={0,0,0,0};
        int count=0;
        int output=0;

        for(int pos=0;pos<4;pos++){

            int value=
                g2_board[g2_index(line,pos,dir)];

            if(value)
                values[count++]=value;
        }

        for(int i=0;i<count;i++){

            if(i+1<count &&
               values[i]==values[i+1]){

                int value=values[i]*2;

                merged[output++]=value;
                g2_score+=value;

                if(value>=2048)
                    g2_won=1;

                i++;

            } else {

                merged[output++]=values[i];
            }
        }

        for(int pos=0;pos<4;pos++){

            int index=g2_index(line,pos,dir);

            if(g2_board[index]!=merged[pos])
                changed=1;

            g2_board[index]=merged[pos];
        }
    }

    if(changed)
        g2_spawn();

    if(changed){

        int largest=0;

        for(int i=0;i<16;i++){
            if(g2_board[i]>largest)
                largest=g2_board[i];
        }

        records_2048(g2_score,largest);
    }

    if(!g2_can_move())
        g2_dead=1;
}

/* Convert number to text */

static void g2_number(int n,char *out)
{
    int place=1000000000;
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

        place=calc_divide(place,10);
    }

    *out=0;
}

/* Tile colors */

static u32 g2_color(int value)
{
    switch(value){

        case 0: return 0x232c36;
        case 2: return 0xd4e1e9;
        case 4: return 0xaecbd9;
        case 8: return 0x669fb8;
        case 16: return 0x488eab;
        case 32: return 0x337b91;
        case 64: return 0x246c77;
        case 128: return 0x278a75;
        case 256: return 0xc59a4a;
        case 512: return 0xd9b44c;
        case 1024: return 0xe79b42;
        case 2048: return 0x44b982;

        default: return 0x7755aa;
    }
}

/* Draw game */

static void g2_draw(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,
        "KIMDECK | 2048",0x44e5c1);

    rect(390,5,80,28,0x3c5f8c);
    draw_text(414,11,"HOME",0xffffff);

    for(int y=0;y<4;y++){
        for(int x=0;x<4;x++){

            int i=y*4+x;
            int value=g2_board[i];

            int bx=25+x*53;
            int by=48+y*53;

            rect(bx,by,48,48,
                 g2_color(value));

            if(value){

                char text[16];
                g2_number(value,text);

                int len=0;
                while(text[len])len++;

                draw_text(
                    bx+(48-len*8)/2,
                    by+16,text,
                    value<=4?
                    0x17212c:0xffffff);
            }
        }
    }

    draw_text(260,49,"SCORE",0xaab9c8);

    char score[16];

    g2_number(g2_score,score);
    draw_text(260,75,score,0x44e5c1);

    char best[16];

    g2_number(records.g2_score,best);

    draw_text(260,95,"BEST:",0xaab9c8);
    draw_text(308,95,best,0xe7c36c);

    rect(260,120,190,36,0x232c36);
    outline(260,120,190,36,0x5a6e82);

    draw_text(323,130,
        "NEW GAME",0xffffff);

    draw_text(260,180,
        "Use arrow keys",0xaab9c8);

    draw_text(260,198,
        "to merge tiles.",0xaab9c8);

    if(g2_dead)
        draw_text(260,235,
            "GAME OVER",0xff7777);

    else if(g2_won)
        draw_text(260,235,
            "YOU WIN!",0x44e5c1);
}

/* Keyboard controls */

static void g2_key(int code)
{
    switch(code){

        case 105: g2_move(0); break;
        case 106: g2_move(1); break;
        case 103: g2_move(2); break;
        case 108: g2_move(3); break;

        default: return;
    }

    g2_draw();
}

/* Touchscreen controls */

static int g2_touch(int x,int y)
{
    if(x>=390 && x<470 &&
       y>=5 && y<33)
        return 1;

    if(x>=260 && x<450 &&
       y>=120 && y<156){

        g2_reset();
        g2_draw();
    }

    return 0;
}

#endif
