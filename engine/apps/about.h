#ifndef KIMDECK_ABOUT_H
#define KIMDECK_ABOUT_H

static void about_row(
    int y,const char *label,const char *value)
{
    draw_text(24,y,label,0x78978e);
    draw_text(160,y,value,0xdce8e4);
}

static void about_draw(void)
{
    settings_header("KIMDECK | About");

    rect(12,43,456,221,0x080e10);
    outline(12,43,456,221,0x31594c);

    splash_large_text(
        46,"KIMDECK",3,0x44e5c1);

    splash_center(
        98,KIMDECK_UNIT " / ONE OF ONE",
        0xaab9c8);

    rect(24,118,432,1,0x31594c);

    about_row(123,"SYSTEM",
        KIMDECK_NAME " OS " KIMDECK_VERSION);

    about_row(142,"HARDWARE",
        "GD7200M / STMP378X");

    about_row(161,"PROCESSOR",
        "ARM926EJ-S");

    about_row(180,"MEMORY",
        "32 MiB");

    about_row(199,"KERNEL",
        "Linux 2.6.30");

    about_row(218,"DEVELOPER",
        KIMDECK_DEVELOPER);

    about_row(237,"AI ASSISTANT",
        KIMDECK_ASSISTANT);
}

#endif
