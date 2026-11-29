
#ifndef KIMDECK_PROCESS_H
#define KIMDECK_PROCESS_H

/* Create independent process */

static int process_fork(void)
{
    register int r0 asm("r0");

    asm volatile("swi 0x900002"
        : "=r"(r0)
        :
        : "memory","cc");

    return r0;
}

/* Execute standalone application */

static int process_exec(const char *path)
{
    const char *argv[2];
    const char *env[2];

    argv[0]=path;
    argv[1]=0;

    env[0]="PATH=/bin:/sbin:/usr/bin";
    env[1]=0;

    register int r0 asm("r0")=(int)path;
    register int r1 asm("r1")=(int)argv;
    register int r2 asm("r2")=(int)env;

    asm volatile("swi 0x90000b"
        : "+r"(r0)
        : "r"(r1),"r"(r2)
        : "memory","cc");

    return r0;
}

/* Wait for application to finish */

static int process_wait(int pid,int *status)
{
    register int r0 asm("r0")=pid;
    register int r1 asm("r1")=(int)status;
    register int r2 asm("r2")=0;
    register int r3 asm("r3")=0;

    asm volatile("swi 0x900072"
        : "+r"(r0)
        : "r"(r1),"r"(r2),"r"(r3)
        : "memory","cc");

    return r0;
}

/* Exit child process */

static void process_exit(int code)
{
    register int r0 asm("r0")=code;

    asm volatile("swi 0x900001"
        : "+r"(r0)
        :
        : "memory","cc");

    for(;;){}
}

/* Launch application and wait */

static int process_run(const char *path)
{
    int pid=process_fork();

    if(pid<0)
        return -1;

    if(pid==0){

        process_exec(path);

        /* Execution failed */

        process_exit(127);
    }

    int status=0;
    int result;

    do {
        result=process_wait(pid,&status);
    } while(result==-4);

    if(result<0)
        return -2;

    if(status&127)
        return -3;

    return (status>>8)&255;
}

#endif
