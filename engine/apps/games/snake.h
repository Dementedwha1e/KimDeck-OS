
#ifndef KIMDECK_SNAKE_H
#define KIMDECK_SNAKE_H

#define SN_W 20
#define SN_H 13
#define SN_MAX 260
#define SN_CELL 16
#define SN_X 12
#define SN_Y 48

static int sn_x[SN_MAX];
static int sn_y[SN_MAX];

static int sn_length;
static int sn_dx,sn_dy;
static int sn_next_dx,sn_next_dy;
static int sn_food_x,sn_food_y;
static int sn_score;
static int sn_paused;
static int sn_dead;
static int sn_won;

static u32 sn_seed=928371;

/* Random number generator */

static u32 sn_random(void)
{
    sn_seed ^= sn_seed<<13;
    sn_seed ^= sn_seed>>17;
    sn_seed ^= sn_seed<<5;
    return sn_seed;
}

/* Check occupied squares */

static int sn_occupied(int x,int y)
{
    for(int i=0;i<sn_length;i++){
        if(sn_x[i]==x && sn_y[i]==y)
            return 1;
    }

    return 0;
}

/* Place food */

static void sn_food(void)
{
    if(sn_length>=SN_MAX){
        sn_won=1;
        return;
    }

    while(1){

        int x=sn_random()&31;
        int y=sn_random()&15;

        if(x>=SN_W || y>=SN_H)
            continue;

        if(!sn_occupied(x,y)){
            sn_food_x=x;
            sn_food_y=y;
            return;
        }
    }
}

/* Reset game */

static void sn_reset(void)
{
    sn_length=4;

    sn_dx=1;
    sn_dy=0;

    sn_next_dx=1;
    sn_next_dy=0;

    sn_score=0;
    sn_paused=1;
    sn_dead=0;
    sn_won=0;

    for(int i=0;i<4;i++){
        sn_x[i]=7-i;
        sn_y[i]=6;
    }

    sn_food();
}

/* Physical arrow controls */

static void sn_key(int code)
{
    int dx=sn_dx;
    int dy=sn_dy;

    switch(code){
        case 103: dx=0; dy=-1; break;
        case 108: dx=0; dy=1; break;
        case 105: dx=-1; dy=0; break;
        case 106: dx=1; dy=0; break;

        case 57:
            sn_paused=!sn_paused;
            return;

        default:
            return;
    }

    if(dx==-sn_dx && dy==-sn_dy)
        return;

    sn_next_dx=dx;
    sn_next_dy=dy;
}

/* Advance game one step */

static void sn_tick(void)
{
    if(sn_paused || sn_dead || sn_won)
        return;

    sn_dx=sn_next_dx;
    sn_dy=sn_next_dy;

    int x=sn_x[0]+sn_dx;
    int y=sn_y[0]+sn_dy;

    if(x<0 || x>=SN_W ||
       y<0 || y>=SN_H){

        sn_dead=1;
        return;
    }

    int eat=
        x==sn_food_x && y==sn_food_y;

    int limit=sn_length-(eat?0:1);

    for(int i=0;i<limit;i++){

        if(sn_x[i]==x && sn_y[i]==y){
            sn_dead=1;
            return;
        }
    }

    if(eat){
        sn_length++;
        sn_score+=10;
    }

    for(int i=sn_length-1;i>0;i--){
        sn_x[i]=sn_x[i-1];
        sn_y[i]=sn_y[i-1];
    }

    sn_x[0]=x;
    sn_y[0]=y;

    if(eat){
        sn_food();
        records_snake(sn_score,sn_length);
    }
}

/* Draw game */

static void sn_draw(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,
        "KIMDECK | Snake",0x44e5c1);

    rect(390,5,80,28,0x3c5f8c);
    draw_text(414,11,"HOME",0xffffff);

    rect(SN_X,SN_Y,320,208,0x101c18);
    outline(SN_X,SN_Y,320,208,0x5a6e82);

    for(int x=0;x<SN_W;x++)
        rect(SN_X+x*16,SN_Y,
             1,208,0x1e3029);

    for(int y=0;y<SN_H;y++)
        rect(SN_X,SN_Y+y*16,
             320,1,0x1e3029);

    if(!sn_won)
        rect(
            SN_X+sn_food_x*16+2,
            SN_Y+sn_food_y*16+2,
            12,12,0xe04646);

    for(int i=0;i<sn_length;i++){

        rect(
            SN_X+sn_x[i]*16+1,
            SN_Y+sn_y[i]*16+1,
            14,14,
            i==0?0x94ffd0:0x44b982);
    }

    draw_text(348,49,"SCORE",0xaab9c8);

    char score[8];

    reader_number(sn_score,score);

    draw_text(348,73,score,0x44e5c1);

    char best[12];
    reader_number(records.snake_score,best);

    draw_text(348,91,"BEST:",0xaab9c8);
    draw_text(396,91,best,0xe7c36c);

    rect(348,112,120,34,0x232c36);
    outline(348,112,120,34,0x5a6e82);

    draw_text(370,121,
        sn_paused?"PLAY":"PAUSE",0xffffff);

    rect(348,158,120,34,0x232c36);
    outline(348,158,120,34,0x5a6e82);
    draw_text(370,167,"RESET",0xffffff);

    draw_text(348,211,"Arrow keys",0xaab9c8);
    draw_text(348,229,"to move",0xaab9c8);

    if(sn_dead){
        rect(72,120,200,48,0x633838);
        draw_text(112,136,
            "GAME OVER",0xffffff);
    }

    else if(sn_won){
        rect(72,120,200,48,0x235c53);
        draw_text(128,136,
            "YOU WIN!",0xffffff);
    }

    else if(sn_paused){
        rect(72,120,200,48,0x232c36);
        draw_text(100,136,
            "PRESS PLAY",0x44e5c1);
    }
}

/* Touch controls */

static int sn_touch(int x,int y)
{
    if(x>=390 && x<470 &&
       y>=5 && y<33)
        return 1;

    if(x>=348 && x<468){

        if(y>=112 && y<146)
            sn_paused=!sn_paused;

        if(y>=158 && y<192)
            sn_reset();
    }

    sn_draw();

    return 0;
}

#endif
