
#ifndef KIMDECK_KEYBOARD_H
#define KIMDECK_KEYBOARD_H

#define KEY_SHIFT 42
#define KEY_SYMBOL 249
#define KEY_SAVE 251
#define KEY_MENU 139
#define KEY_CLEAR 1

struct pollfd {
    int fd;
    short events;
    short revents;
};

static int keyboard_fd=-1;
static int keyboard_shift=0;
static int keyboard_symbol=0;

/* Input polling */

static int input_poll(struct pollfd *fds,int count)
{
    register int r0 asm("r0")=(int)fds;
    register int r1 asm("r1")=count;
    register int r2 asm("r2")=
        current_app==7 ? 50 : 1000;

    asm volatile("swi 0x9000a8"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    return r0;
}

/* Normal characters */

static const char keyboard_map[128]={
    [2]='1', [3]='2', [4]='3',
    [5]='4', [6]='5', [7]='6',
    [8]='7', [9]='8', [10]='9',
    [11]='0', [12]='-', [13]='=',
    [16]='q', [17]='w', [18]='e',
    [19]='r', [20]='t', [21]='y',
    [22]='u', [23]='i', [24]='o',
    [25]='p', [26]='[', [27]=']',
    [30]='a', [31]='s', [32]='d',
    [33]='f', [34]='g', [35]='h',
    [36]='j', [37]='k', [38]='l',
    [39]=';', [40]='"',
    [44]='z', [45]='x', [46]='c',
    [47]='v', [48]='b', [49]='n',
    [50]='m', [51]=',', [52]='.',
    [53]='/', [55]='*', [56]='?',
    [57]=' '
};

/* Original SHIFT symbols */

static const char keyboard_shift_map[128]={
    [2]='@',
    [3]=':',
    [4]=';',
    [5]='-',
    [6]='.',
    [7]='\'',
    [8]=',',
    [9]='/',
    [10]='#',
    [55]='!',
    [56]='&'
};

/* Original SMBL symbols */

static const char keyboard_symbol_map[128]={
    [20]='+',
    [21]='_',
    [24]='%',
    [30]='(',
    [38]='|',
    [44]=')',
    [47]='<',
    [48]='>',
    [10]='$',
    [28]='='
};

/* Character translation */

static char keyboard_character(int code)
{
    if(code<0 || code>=128)
        return 0;

    if(keyboard_symbol &&
       keyboard_symbol_map[code])
        return keyboard_symbol_map[code];

    if(keyboard_shift &&
       keyboard_shift_map[code])
        return keyboard_shift_map[code];

    char c=keyboard_map[code];

    if(keyboard_shift &&
       c>='a' && c<='z')
        c-=32;

    return c;
}

/* Display active typing mode */

static void keyboard_indicator(void)
{
    if(current_app!=0 &&
       current_app!=10)
        return;

    rect(310,8,72,22,0x1c242e);

    if(keyboard_shift){

        draw_text(
            318,11,"SHIFT",0x65cde9);

    } else if(keyboard_symbol){

        draw_text(
            318,11,"SMBL",0xe5b968);

    } else {

        draw_text(
            318,11,"abc",0xaab9c8);
    }
}

static void keyboard_redraw(void)
{
    if(current_app==0)
        note_draw();

    if(current_app==10)
        term_draw();

    keyboard_indicator();
}

/* Notes cursor navigation */

static void note_vertical(int direction)
{
    int row,col;

    note_position(&row,&col);

    int target=row+direction;

    if(target<0)
        return;

    int best=-1;
    int r=0;
    int c=0;

    for(int i=0;i<=note_length;i++){

        if(r==target){

            best=i;

            if(c>=col)
                break;
        }

        if(r>target)
            break;

        if(i==note_length)
            break;

        if(note_text[i]=='\n'){
            r++;
            c=0;
        } else {
            c++;

            if(c>=NOTE_COLS){
                r++;
                c=0;
            }
        }
    }

    if(best>=0)
        note_cursor=best;
}

/* Physical keyboard handler */

static void keyboard_handle(void)
{
    unsigned char data[12];

    int n=call3(
        3,keyboard_fd,(int)data,12);

    if(n!=12)
        return;

    int code=data[0] | (data[1]<<8);

    int state=
        data[4] |
        (data[5]<<8) |
        (data[6]<<16) |
        ((u32)data[7]<<24);

    /* Recovery keyboard navigation */

    if(current_app==RECOVERY_APP){

        if(code==KEY_MENU && state==1)
            recovery_back();

        return;
    }

    /* SHIFT toggle */

    if(code==KEY_SHIFT){

        if(state==1){

            keyboard_shift=
                !keyboard_shift;

            keyboard_symbol=0;

            keyboard_redraw();
        }

        return;
    }

    /* SMBL toggle */

    if(code==KEY_SYMBOL){

        if(state==1){

            keyboard_symbol=
                !keyboard_symbol;

            keyboard_shift=0;

            keyboard_redraw();
        }

        return;
    }

    if(state==0)
        return;

    /* Filename editing */

    if(current_app==0 && note_mode==3){

        int n=file_len(note_rename_name);

        if(code==KEY_MENU){

            note_mode=0;

        } else if(code==KEY_CLEAR){

            note_rename_name[0]=0;
            note_rename_error=0;

        } else if(code==14){

            if(n>0)
                note_rename_name[n-1]=0;

            note_rename_error=0;

        } else if(code==28 || code==KEY_SAVE){

            if(state==1)
                note_rename_accept();

        } else {

            char c=keyboard_character(code);

            if(n<32 && file_note_char(c)){

                note_rename_name[n]=c;
                note_rename_name[n+1]=0;
                note_rename_error=0;
            }
        }

        keyboard_redraw();
        return;
    }

    /* MENU navigation */

    if(code==KEY_MENU){

        if(state!=2){

            if(current_app==0){

                note_mode=0;

                if(note_dirty && note_save()<0){
                    keyboard_redraw();
                    return;
                }
            }

            if(current_app==1)
                reader_close();

            keyboard_shift=0;
            keyboard_symbol=0;

            current_app=-1;
            draw_menu(0);
        }

        return;
    }

    /* Ignore typing outside the note editor */

    if(current_app==0 && note_mode!=0)
        return;

    /* 2048 */

    if(current_app==8){

        g2_key(code);
        return;
    }

    /* Snake */

    if(current_app==7){

        if(code==57 && state!=1)
            return;

        sn_key(code);
        sn_draw();

        return;
    }

    char c=keyboard_character(code);

    /* Terminal */

    if(current_app==10){

        if(code==KEY_CLEAR){

            term_clear();

            term_length=0;
            term_command[0]=0;

            keyboard_redraw();
            return;
        }

        if(keyboard_symbol &&
           code==28){

            term_key(0,'=');

        } else {

            term_key(code,c);
        }

        keyboard_indicator();

        return;
    }

    /* Notes */

    if(current_app!=0)
        return;

    if(code==KEY_SAVE){

        if(state==1)
            note_save();

        keyboard_redraw();
        return;
    }

    if(code==KEY_CLEAR){

        note_backspace();
        keyboard_redraw();

        return;
    }

    if(keyboard_symbol &&
       code==28){

        note_insert('=');
        keyboard_redraw();

        return;
    }

    switch(code){

        case 14:
            note_backspace();
            break;

        case 28:
            note_insert('\n');
            break;

        case 105:
            if(note_cursor>0)
                note_cursor--;
            break;

        case 106:
            if(note_cursor<note_length)
                note_cursor++;
            break;

        case 103:
            note_vertical(-1);
            break;

        case 108:
            note_vertical(1);
            break;

        default:

            if(c)
                note_insert(c);

            break;
    }

    keyboard_redraw();
}

#endif
