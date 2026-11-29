#ifndef KIMDECK_ABOUT_H
#define KIMDECK_ABOUT_H

static void about_row(
    int y,const char *label,const char *value)
{
    draw_text(24,y,label,KD_LABEL);
    draw_text(160,y,value,KD_TEXT);
}

static void about_draw(void)
{
    settings_header("KIMDECK | About");

    rect(12,43,456,221,KD_BG);
    outline(12,43,456,221,KD_BORDER);

    splash_large_text(
        46,"KIMDECK",3,KD_ACCENT);

    splash_center(
        98,KIMDECK_UNIT " / ONE OF ONE",
        KD_MUTED);

    rect(24,118,432,1,KD_BORDER);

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
