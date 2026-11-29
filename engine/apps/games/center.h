
#ifndef KIMDECK_GAME_CENTER_H
#define KIMDECK_GAME_CENTER_H

static void games_record(
    int x,int y,const char *label,int value)
{
    char number[16];

    g2_number(value,number);

    draw_text(x,y,label,KD_MUTED);

    int len=0;
    while(label[len])len++;

    draw_text(x+len*8,y,number,KD_WARNING);
}

static void games_draw(void)
{
    rect(0,0,480,272,KD_BG);
    rect(0,0,480,38,KD_HEADER);

    draw_text(12,11,
        "KIMDECK | Game Center",KD_ACCENT);

    if(records_error)
        draw_text(220,11,"SAVE ERROR",KD_ERROR_TEXT);

    rect(390,5,80,28,KD_NAV);
    draw_text(414,11,"HOME",KD_WHITE);

    rect(220,5,152,28,KD_NAV);
    outline(220,5,152,28,KD_ACCENT);
    draw_text(264,11,"EXTERNAL",KD_WHITE);


    rect(20,55,440,58,KD_PANEL);
    outline(20,55,440,58,KD_CONTROL_BORDER);

    draw_text(35,65,"MINESWEEPER",KD_WHITE);
    games_record(35,85,"Wins: ",records.ms_wins);
    games_record(240,65,"Best sec: ",records.ms_best_time);
    games_record(240,85,"Played: ",records.ms_played);

    rect(20,125,440,58,KD_PANEL);
    outline(20,125,440,58,KD_CONTROL_BORDER);

    draw_text(35,135,"SNAKE",KD_WHITE);
    games_record(35,155,"Longest: ",records.snake_length);
    games_record(240,135,"Best: ",records.snake_score);

    rect(20,195,440,58,KD_PANEL);
    outline(20,195,440,58,KD_CONTROL_BORDER);

    draw_text(35,205,"2048",KD_WHITE);
    games_record(35,225,"Best tile: ",records.g2_tile);
    games_record(240,205,"Best: ",records.g2_score);
}

static int games_touch(int x,int y)
{

    if(x>=220 && x<372 &&
       y>=5 && y<33)
        return 4;

    if(x>=390 && x<470 &&
       y>=5 && y<33)
        return -1;

    if(x>=20 && x<460){

        if(y>=55 && y<113)
            return 1;

        if(y>=125 && y<183)
            return 2;

        if(y>=195 && y<253)
            return 3;
    }

    return 0;
}

#endif
