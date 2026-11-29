#include "main.h"
#include <sys/wait.h>

static void do_ps(int opt_a, int opt_u, int opt_x);

void run_ps(void) {
    WINDOW *ps_win = recreate_menu_win(NULL);
    int highlight = 1;
    int opt_a = 0;
    int opt_u = 0;
    int opt_x = 0;

    while (ps_win != NULL) {
        werase(ps_win);
        box(ps_win, 0, 0);

        mvwprintw(ps_win, 0, 4, " ps - Process List Options ");
        mvwprintw(ps_win, 2, 3, "Toggle Options (Press Space to select):");

        if (highlight == 1) wattron(ps_win, A_REVERSE);
        mvwprintw(ps_win, 4, 5, "[%c] a Include other users", opt_a ? 'X' : ' ');
        if (highlight == 1) wattroff(ps_win, A_REVERSE);

        if (highlight == 2) wattron(ps_win, A_REVERSE);
        mvwprintw(ps_win, 5, 5, "[%c] u Show user, CPU and memory", opt_u ? 'X' : ' ');
        if (highlight == 2) wattroff(ps_win, A_REVERSE);

        if (highlight == 3) wattron(ps_win, A_REVERSE);
        mvwprintw(ps_win, 6, 5, "[%c] x Include processes without a terminal",
                  opt_x ? 'X' : ' ');
        if (highlight == 3) wattroff(ps_win, A_REVERSE);

        if (highlight == 4) wattron(ps_win, A_REVERSE);
        mvwprintw(ps_win, 8, 15, " Enter - Run ");
        if (highlight == 4) wattroff(ps_win, A_REVERSE);

        mvwprintw(ps_win, 10, 3, "Up/Down Move | Space Toggle | Esc Go Back");
        wrefresh(ps_win);

        switch (wgetch(ps_win)) {
            case KEY_RESIZE:
                ps_win = recreate_menu_win(ps_win);
                break;
            case KEY_UP:
                if (highlight > 1) highlight--;
                break;
            case KEY_DOWN:
                if (highlight < 4) highlight++;
                break;
            case ' ':
                if (highlight == 1) opt_a = !opt_a;
                else if (highlight == 2) opt_u = !opt_u;
                else if (highlight == 3) opt_x = !opt_x;
                break;
            case '\n':
            case KEY_ENTER:
                if (highlight == 4) {
                    do_ps(opt_a, opt_u, opt_x);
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

static void do_ps(int opt_a, int opt_u, int opt_x) {
    char options[4];
    int count = 0;

    if (opt_a) options[count++] = 'a';
    if (opt_u) options[count++] = 'u';
    if (opt_x) options[count++] = 'x';
    options[count] = '\0';

    char *arglist[] = {"ps", count > 0 ? options : NULL, NULL};
    int exit_status;

    endwin();
    printf("\n[실행할 명령어]: ps%s%s\n", count > 0 ? " " : "", options);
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