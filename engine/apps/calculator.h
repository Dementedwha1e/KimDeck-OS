
#ifndef KIMDECK_CALCULATOR_H
#define KIMDECK_CALCULATOR_H

static int calc_value = 0;
static int calc_saved = 0;
static char calc_op = 0;
static int calc_new = 1;
static int calc_error = 0;

static const char *calc_keys[16] = {
    "7", "8", "9", "/",
    "4", "5", "6", "*",
    "1", "2", "3", "-",
    "C", "0", "=", "+"
};

static void calc_reset(void)
{
    calc_value = 0;
    calc_saved = 0;
    calc_op = 0;
    calc_new = 1;
    calc_error = 0;
}

/* Integer division without external libraries */

static int calc_divide(int a, int b)
{
    unsigned int x = a < 0 ? -a : a;
    unsigned int y = b < 0 ? -b : b;
    unsigned int q = 0;

    for(int i=30; i>=0; i--){
        if((x >> i) >= y){
            x -= y << i;
            q |= 1u << i;
        }
    }

    return ((a<0) != (b<0)) ? -(int)q : (int)q;
}

static void calc_evaluate(void)
{
    int a = calc_saved;
    int b = calc_value;
    int result = b;

    switch(calc_op){
        case '+': result = a+b; break;
        case '-': result = a-b; break;
        case '*': result = a*b; break;
        case '/':
            if(b==0){
                calc_error=1;
                return;
            }
            result=calc_divide(a,b);
            break;
    }

    if(result > 999999 || result < -999999){
        calc_error=1;
        return;
    }

    calc_value=result;
    calc_op=0;
    calc_new=1;
}

static void calc_press(char key)
{
    if(key=='C'){
        calc_reset();
        return;
    }

    if(calc_error) return;

    if(key>='0' && key<='9'){
        if(calc_new){
            calc_value=0;
            calc_new=0;
        }

        if(calc_value<=99999)
            calc_value=calc_value*10+key-'0';

        return;
    }

    if(key=='='){
        calc_evaluate();
        return;
    }

    if(calc_op && !calc_new)
        calc_evaluate();

    if(calc_error) return;

    calc_saved=calc_value;
    calc_op=key;
    calc_new=1;
}

/* Convert a number to displayable text */

static void calc_string(char *out)
{
    if(calc_error){
        out[0]='E';
        out[1]='R';
        out[2]='R';
        out[3]='O';
        out[4]='R';
        out[5]=0;
        return;
    }

    int n=calc_value;

    if(n<0){
        *out++='-';
        n=-n;
    }

    int place=100000;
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

/* Render calculator interface */

static void calc_draw(void)
{
    rect(0,0,480,272,0x12161c);
    rect(0,0,480,38,0x1c242e);

    draw_text(12,11,"KIMDECK | Calculator",0x44e5c1);

    rect(390,5,80,28,0x3c5f8c);
    draw_text(414,11,"HOME",0xffffff);

    rect(12,46,456,43,0x080d12);
    outline(12,46,456,43,0x5a6e82);

    char display[16];
    calc_string(display);

    int len=0;
    while(display[len]) len++;

    draw_text(450-len*8,59,display,0x44e5c1);

    for(int i=0;i<16;i++){
        int x=12+(i%4)*116;
        int y=98+(i/4)*43;

        u32 color=0x232c36;

        if(i%4==3) color=0x3c5f8c;
        if(i==14) color=0x235c53;
        if(i==12) color=0x633838;

        rect(x,y,108,36,color);
        outline(x,y,108,36,0x5a6e82);
        draw_text(x+50,y+10,
                  calc_keys[i],0xffffff);
    }
}

/* Return 1 when HOME is pressed */

static int calc_touch(int x,int y)
{
    if(x>=390 && x<470 && y>=5 && y<33)
        return 1;

    for(int i=0;i<16;i++){
        int bx=12+(i%4)*116;
        int by=98+(i/4)*43;

        if(x>=bx && x<bx+108 &&
           y>=by && y<by+36){

            calc_press(calc_keys[i][0]);
            calc_draw();
            break;
        }
    }

    return 0;
}

#endif
