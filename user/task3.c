#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        printf("Ошибка создания pipe\n");
        exit(1);
    }

    int pid = fork();
    if (pid == -1) {
        printf("Ошибка создания копии процесса\n");
        exit(1);
    }

    if (pid == 0) {
        if (close(0) == -1) {
            printf("Ошибка закрытия stdin\n");
            exit(1);
        }
        dup(pipefd[0]);

        if (close(pipefd[0]) == -1) {
            printf("Ошибка закрытия конца пайпа для чтения\n");
            exit(1);
        }

        if (close(pipefd[1]) == -1) {
            printf("Ошибка закрытия конца пайпа для записи\n");
            exit(1);
        }

        char *args[] = {"/wc", 0};
        exec("/wc", args);

        printf("Ошибка выполнения exec\n");
        exit(1);
    } else {
        if (close(pipefd[0]) == -1) {
            printf("Ошибка закрытия конца пайпа для чтения\n");
            exit(1);
        }
    
        for (int i = 1; i < argc; i++) {
            write(pipefd[1], argv[i], strlen(argv[i]));
            write(pipefd[1], "\n", 1);
        }

        if (close(pipefd[1]) == -1) {
            printf("Ошибка закрытия конца пайпа для записи\n");
            exit(1);
        }

        wait(0);
        exit(0);
    }
}
