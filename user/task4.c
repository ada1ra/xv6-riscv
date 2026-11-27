#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Use: %s <ar1> <arg2> ...\n", argv[0]);
        exit(0);
    }

    int p[2];
    if (pipe(p) == -1) {
        perror("Pipe creating error\n");
        exit(1);
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork error");
        exit(1);
    }

    if (pid == 0) {
        close(p[1]);

        char buffer[1024];
        ssize_t bytes_read;
        while ((bytes_read = read(p[0], buffer, sizeof(buffer))) > 0)
            write(1, buffer, bytes_read);
        if (bytes_read == -1) {
            perror("Read error");
            exit(1);
        }
        close(p[0]);
        exit(0);
    }

    else {
        close(p[0]);
        for (int i = 1; i < argc; i++) {
            size_t len = strlen(argv[i]);
            if (write(p[1], argv[i], len) != (ssize_t)len) {
                perror("Write error");
                close(p[1]);
                wait(NULL);
                exit(1);
            }
            char newline = '\n';
            if (write(p[1], &newline, 1) != 1) {
                perror("Write newliine error");
                close(p[1]);
                wait(NULL);
                exit(1);
            }
        }

        close(p[1]);
        wait(NULL);
        exit(0);
    }
}
