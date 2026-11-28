#include "main.h"
#include <sys/wait.h>

void run_ps(void) {
    char *arglist[] = {"ps", NULL};
    int exit_status;

    endwin();
    puts("\n[실행할 명령어]: ps");
    puts("----------------------------------------");
    fflush(stdout);

    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
    } else if (pid == 0) {
        execvp(arglist[0], arglist);
        perror("execvp");
        _exit(EXIT_FAILURE);
    } else {
        pid_t finished;

        do {
            finished = wait(&exit_status);
        } while (finished != pid && (finished != -1 || errno == EINTR));

        if (finished == -1) {
            perror("wait");
        }
    }

    puts("----------------------------------------");
    fputs("계속하려면 Enter를 누르세요...", stdout);
    fflush(stdout);
    getchar();
    refresh();
}