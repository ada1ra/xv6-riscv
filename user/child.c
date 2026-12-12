#include "kernel/types.h"
#include "user/user.h"
#define PAUSE (10*100/10) //10 сек * 100 мс / 10 тиков = 10 сек

void
child(char* flag)
{
    int pid = fork();
    int id = getpid();

    if (pid < 0){
        printf("Error: fork\n");
        exit(1);
    }
    if (pid == 0){
        pause(PAUSE);
        exit(1);
    }

    printf("Parent: %d, Child: %d\n", id, pid);
    int status;

    if (!strcmp(flag, "wait")){
        int terminated_process = wait(&status);
        printf("Terminated process: %d, returned: %d\n", terminated_process, status);
        exit(0);
    } else if (!strcmp(flag, "kill")){
        kill(pid);
        int terminated_process = wait(&status);
        printf("Killed process: %d, returned: %d\n", terminated_process, status);
        exit(0);
    } else {
        printf("Argument wait or kill\n");
    }
}

int
main(int argc, char* argv[])
{
    if (argc < 2){
        printf("Add argument wait or kill\n");
        exit(1);
    }
    child(argv[1]);
    exit(0);
}
