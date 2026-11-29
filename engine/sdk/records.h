
#ifndef KIMDECK_RECORDS_H
#define KIMDECK_RECORDS_H

#define RECORD_MAGIC 0x4B445231

struct game_records {
    u32 magic;

    int snake_score;
    int snake_length;

    int g2_score;
    int g2_tile;

    int ms_best_time;
    int ms_wins;
    int ms_played;
};

static struct game_records records;

static int records_dirty=0;
static int records_error=0;

/* Initialize default records */

static void records_defaults(void)
{
    records.magic=RECORD_MAGIC;

    records.snake_score=0;
    records.snake_length=0;

    records.g2_score=0;
    records.g2_tile=0;

    records.ms_best_time=0;
    records.ms_wins=0;
    records.ms_played=0;

    records_dirty=0;
    records_error=0;
}

/* Load existing records */

static void records_load(void)
{
    records_defaults();

    if(storage_load(
        "records",
        &records,
        sizeof(records))<0){

        records_defaults();
        return;
    }

    if(records.magic!=RECORD_MAGIC ||
       records.snake_score<0 ||
       records.snake_length<0 ||
       records.snake_length>260 ||
       records.g2_score<0 ||
       records.g2_tile<0 ||
       records.ms_best_time<0 ||
       records.ms_wins<0 ||
       records.ms_played<records.ms_wins){

        records_defaults();
    }
}

/* Save changed records */

static void records_save(void)
{
    if(!records_dirty)
        return;

    if(storage_save(
        "records",
        &records,
        sizeof(records))==0){

        records_dirty=0;
        records_error=0;

    } else {

        records_error=1;
    }
}

/* Update Snake records */

static int records_snake(
    int score,int length)
{
    int improved=0;

    if(score>records.snake_score){
        records.snake_score=score;
        improved=1;
    }

    if(length>records.snake_length){
        records.snake_length=length;
        improved=1;
    }

    if(improved)
        records_dirty=1;

    records_save();

    return improved;
}

/* Update 2048 records */

static int records_2048(
    int score,int tile)
{
    int improved=0;

    if(score>records.g2_score){
        records.g2_score=score;
        improved=1;
    }

    if(tile>records.g2_tile){
        records.g2_tile=tile;
        improved=1;
    }

    if(improved)
        records_dirty=1;

    records_save();

    return improved;
}

/* Record completed Minesweeper game */

static int records_minesweeper(
    int won,int seconds)
{
    int improved=0;

    records.ms_played++;

    if(won){

        records.ms_wins++;

        if(seconds<1)
            seconds=1;

        if(records.ms_best_time==0 ||
           seconds<records.ms_best_time){

            records.ms_best_time=seconds;
            improved=1;
        }
    }

    records_dirty=1;
    records_save();

    return improved;
}

/* Reset all records */

static void records_reset(void)
{
    records_defaults();
    records_dirty=1;
    records_save();
}

#endif
