#include "main.h"
#include <sys/wait.h>

static void do_ps(int opt_aux);

void run_ps(void) {
    WINDOW *ps_win = recreate_menu_win(NULL);
    int highlight = 1;
    int opt_aux = 0;

    while (ps_win != NULL) {
        werase(ps_win);
        box(ps_win, 0, 0);

        mvwprintw(ps_win, 0, 4, " ps - Process List Options ");
        mvwprintw(ps_win, 2, 3, "Toggle Options (Press Space to select):");

        if (highlight == 1) wattron(ps_win, A_REVERSE);
        mvwprintw(ps_win, 4, 5, "[%c] aux Show all processes in detail",
                  opt_aux ? 'X' : ' ');
        if (highlight == 1) wattroff(ps_win, A_REVERSE);

        if (highlight == 2) wattron(ps_win, A_REVERSE);
        mvwprintw(ps_win, 7, 15, " Enter - Run ");
        if (highlight == 2) wattroff(ps_win, A_REVERSE);

        mvwprintw(ps_win, 9, 3, "Up/Down Move | Space Toggle | Esc Go Back");
        wrefresh(ps_win);

        switch (wgetch(ps_win)) {
            case KEY_RESIZE:
                ps_win = recreate_menu_win(ps_win);
                break;
            case KEY_UP:
                highlight = 1;
                break;
            case KEY_DOWN:
                highlight = 2;
                break;
            case ' ':
                if (highlight == 1) opt_aux = !opt_aux;
                break;
            case '\n':
            case KEY_ENTER:
                if (highlight == 2) {
                    do_ps(opt_aux);
                    touchwin(ps_win);
                }
                break;
            case 27: // Esc
            case ERR:
                delwin(ps_win);
                return;
        }
    }
}

static void do_ps(int opt_aux) {
    char *arglist[] = {"ps", opt_aux ? "aux" : NULL, NULL};
    int exit_status;

    endwin();
    printf("\n[실행할 명령어]: %s\n", opt_aux ? "ps aux" : "ps");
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

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
    refresh();
}