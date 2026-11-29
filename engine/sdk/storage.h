
#ifndef KIMDECK_STORAGE_H
#define KIMDECK_STORAGE_H

#define SAVE_ROOT "/tmp/sdcard/KimDeck/saves/"

/* Flush file contents to storage */

static int storage_sync(int fd)
{
    register int r0 asm("r0")=fd;

    asm volatile("swi 0x900076"
        : "+r"(r0)
        :
        : "memory","cc");

    return r0;
}

/* Rename file */

static int storage_rename(
    const char *oldpath,
    const char *newpath)
{
    register int r0 asm("r0")=(int)oldpath;
    register int r1 asm("r1")=(int)newpath;

    asm volatile("swi 0x900026"
        : "+r"(r0)
        : "r"(r1)
        : "memory","cc");

    return r0;
}

/* Delete temporary file */

static int storage_unlink(const char *path)
{
    register int r0 asm("r0")=(int)path;

    asm volatile("swi 0x90000a"
        : "+r"(r0)
        :
        : "memory","cc");

    return r0;
}

/* Construct safe save file path */

static int storage_path(
    char *out,const char *name,int temporary)
{
    const char *root=SAVE_ROOT;
    int pos=0;
    int len=0;

    while(*root)
        out[pos++]=*root++;

    while(*name){

        char c=*name++;

        if(!((c>='a' && c<='z') ||
             (c>='A' && c<='Z') ||
             (c>='0' && c<='9') ||
             c=='_' || c=='-'))
            return -1;

        if(len>=48)
            return -1;

        out[pos++]=c;
        len++;
    }

    if(!len)
        return -1;

    out[pos++]='.';

    if(temporary){
        out[pos++]='t';
        out[pos++]='m';
        out[pos++]='p';
    } else {
        out[pos++]='d';
        out[pos++]='a';
        out[pos++]='t';
    }

    out[pos]=0;

    return 0;
}

/* Load persistent data */

static int storage_load(
    const char *name,void *data,int size)
{
    char path[128];

    if(size<=0)
        return -1;

    if(storage_path(path,name,0)<0)
        return -1;

    int fd=call3(5,(int)path,0,0);

    if(fd<0)
        return -1;

    int total=0;
    unsigned char *buf=data;

    while(total<size){

        int n=call3(
            3,fd,(int)(buf+total),
            size-total);

        if(n<=0){
            call3(6,fd,0,0);
            return -1;
        }

        total+=n;
    }

    unsigned char extra;
    int end=call3(3,fd,(int)&extra,1);

    call3(6,fd,0,0);

    return end==0 ? 0 : -1;
}

/* Save data using temporary file */

static int storage_save(
    const char *name,
    const void *data,int size)
{
    char path[128];
    char temp[128];

    if(size<=0)
        return -1;

    if(storage_path(path,name,0)<0)
        return -1;

    if(storage_path(temp,name,1)<0)
        return -1;

    /* O_WRONLY | O_CREAT | O_TRUNC */

    int fd=call3(5,(int)temp,0x241,0644);

    if(fd<0)
        return -1;

    int total=0;
    const unsigned char *buf=data;

    while(total<size){

        int n=call3(
            4,fd,(int)(buf+total),
            size-total);

        if(n<=0){
            call3(6,fd,0,0);
            storage_unlink(temp);
            return -1;
        }

        total+=n;
    }

    int result=storage_sync(fd);
    int closed=call3(6,fd,0,0);

    if(result<0 || closed<0){
        storage_unlink(temp);
        return -1;
    }

    if(storage_rename(temp,path)<0){
        storage_unlink(temp);
        return -1;
    }

    /* Flush filesystem changes */

    register int r0 asm("r0")=0;

    asm volatile("swi 0x900024"
        : "+r"(r0)
        :
        : "memory","cc");

    return 0;
}

/* Read live SD card filesystem capacity in MiB */

static int storage_capacity(
    int *total,int *used,int *available)
{
    u32 info[16];

    register int r0 asm("r0")=
        (int)"/tmp/sdcard";

    register int r1 asm("r1")=(int)info;

    asm volatile("swi 0x900063"
        : "+r"(r0)
        : "r"(r1)
        : "memory","cc");

    if(r0<0)
        return -1;

    /* Verify FAT filesystem */

    if(info[0]!=0x4d44)
        return -1;

    u32 block_size=info[10];

    if(!block_size)
        block_size=info[1];

    if(!block_size ||
       !info[2] ||
       info[3]>info[2] ||
       info[4]>info[3])
        return -1;

    *total=(int)(
        ((unsigned long long)info[2]*
        block_size)>>20);

    *used=(int)(
        ((unsigned long long)(info[2]-info[3])*
        block_size)>>20);

    *available=(int)(
        ((unsigned long long)info[4]*
        block_size)>>20);

    return *total>0 ? 0 : -1;
}


#endif
