
#define _POSIX_C_SOURCE 200809L
#include "main.h"

// 1. Convert numeric or symbolic mode
static int parse_mode(const char *input,
                      mode_t old_mode,
                      mode_t *new_mode) {

    // Numeric mode
    if (strlen(input) == 3 &&
        strspn(input, "01234567") == 3) {

        *new_mode = (mode_t)strtol(input, NULL, 8);
        return 1;
    }

    // Symbolic mode
    const char *p = input;

    int user = 0;
    int group = 0;
    int other = 0;

    // Determine target users
    while (*p != '\0') {

        if (*p == 'u')
            user = 1;
        else if (*p == 'g')
            group = 1;
        else if (*p == 'o')
            other = 1;
        else if (*p == 'a')
            user = group = other = 1;
        else
            break;

        p++;
    }

    if (!user && !group && !other)
        return 0;

    // Determine operation
    char op = *p;

    if (op != '+' && op != '-' && op != '=')
        return 0;

    p++;

    // Determine permissions
    int permission = 0;

    if (*p == '\0' && op != '=')
        return 0;

    while (*p != '\0') {

        if (*p == 'r')
            permission |= 4;
        else if (*p == 'w')
            permission |= 2;
        else if (*p == 'x')
            permission |= 1;
        else
            return 0;

        p++;
    }

    mode_t mask = 0;
    mode_t bits = 0;

    if (user) {
        mask |= 0700;
        bits |= permission << 6;
    }

    if (group) {
        mask |= 0070;
        bits |= permission << 3;
    }

    if (other) {
        mask |= 0007;
        bits |= permission;
    }

    *new_mode = old_mode & 07777;

    if (op == '+')
        *new_mode |= bits;

    else if (op == '-')
        *new_mode &= ~bits;

    else if (op == '=')
        *new_mode = (*new_mode & ~mask) | bits;

    return 1;
}


// 2. Change file permissions
static void change_permission(const char *path,
                              const char *input) {

    struct stat st;

    if (stat(path, &st) != 0) {
        perror(path);
        return;
    }

    mode_t old_mode = st.st_mode & 07777;
    mode_t new_mode;

    if (!parse_mode(input, old_mode, &new_mode)) {

        printf("[Error] Invalid permission mode.\n");
        return;
    }

    if (chmod(path, new_mode) != 0) {
        perror(path);
        return;
    }

    if (stat(path, &st) != 0) {
        perror(path);
        return;
    }

    printf("[Success] Permissions changed.\n");
    printf("File     : %s\n", path);
    printf("Old mode : %03o\n",
           (unsigned int)old_mode);
    printf("New mode : %03o\n",
           (unsigned int)(st.st_mode & 07777));
}


// 3. Display permission guide
static void draw_permission_guide(WINDOW *win,
                                  int win_w) {

    int right_x = win_w / 2 + 2;

    // Numeric mode
    mvwprintw(win, 4, 3, "[ Numeric Mode ]");

    mvwprintw(win, 6, 3, "0: ---     4: r--");
    mvwprintw(win, 7, 3, "1: --x     5: r-x");
    mvwprintw(win, 8, 3, "2: -w-     6: rw-");
    mvwprintw(win, 9, 3, "3: -wx     7: rwx");

    mvwprintw(win, 10, 3,
              "r = 4, w = 2, x = 1");

    mvwprintw(win, 11, 3,
              "Order: Owner / Group / Others");

    mvwprintw(win, 12, 3,
              "Example: 755, 644");

    // Vertical separator
    mvwvline(win, 4, win_w / 2, ACS_VLINE, 9);

    // Symbolic mode
    mvwprintw(win, 4, right_x,
              "[ Symbolic Mode ]");

    mvwprintw(win, 6, right_x,
              "u: Owner    g: Group");

    mvwprintw(win, 7, right_x,
              "o: Others   a: All");

    mvwprintw(win, 8, right_x,
              "+: Add      -: Remove");

    mvwprintw(win, 9, right_x,
              "=: Set");

    mvwprintw(win, 11, right_x,
              "r: Read  w: Write  x: Execute");

    mvwprintw(win, 12, right_x,
              "Example: u+x, g-w, o=rx");
}


// 4. Main chmod TUI
void run_chmod() {

    int c;

    char mode_input[64] = "";
    char path[256] = "";
    char cwd[PATH_MAX_LEN];

    CdFileItem items[CD_MAX_ITEMS];

    WINDOW *chmod_win = recreate_menu_win(NULL);

    if (chmod_win == NULL)
        return;

    while (1) {

        int win_h, win_w;

        getmaxyx(chmod_win, win_h, win_w);

        werase(chmod_win);

        // Minimum size required to display the guide
        if (win_h < 21 || win_w < 68) {

            mvwaddnstr(chmod_win, 0, 0,
                       "Resize terminal or press Esc.",
                       win_w - 1);

            wrefresh(chmod_win);

            c = wgetch(chmod_win);

            if (c == 27)
                break;

            if (c == KEY_RESIZE) {

                chmod_win = recreate_menu_win(chmod_win);

                if (chmod_win == NULL)
                    return;
            }

            continue;
        }

        // Screen layout
        int run_y = 14;
        int mode_y = 16;
        int path_y = 17;
        int status_y = 18;
        int help_y = win_h - 2;

        box(chmod_win, 0, 0);

        mvwprintw(chmod_win, 0, 4,
                  " chmod - Change Permissions ");

        // Current working directory
        if (getcwd(cwd, sizeof(cwd)) != NULL) {

            mvwprintw(chmod_win, 2, 3,
                      "Current Path: %.*s",
                      win_w - 18, cwd);
        }

        // Permission guide
        mvwhline(chmod_win, 3, 2,
                 ACS_HLINE, win_w - 4);

        draw_permission_guide(chmod_win, win_w);

        mvwhline(chmod_win, 13, 2,
                 ACS_HLINE, win_w - 4);

        // Execute button
        wattron(chmod_win, A_REVERSE);

        mvwprintw(chmod_win, run_y,
                  (win_w - 13) / 2,
                  " Enter - Run ");

        wattroff(chmod_win, A_REVERSE);

        // Input fields
        mvwprintw(chmod_win, mode_y, 3,
                  "Mode > ");

        mvwprintw(chmod_win, path_y, 3,
                  "Path > ");

        // Keyboard guide
        mvwprintw(chmod_win, help_y, 3,
                  "Enter Run | Tab Complete | Esc Back");

        wrefresh(chmod_win);

        c = wgetch(chmod_win);

        switch (c) {

            case KEY_RESIZE:

                chmod_win = recreate_menu_win(chmod_win);

                if (chmod_win == NULL)
                    return;

                continue;

            case 10:
            case KEY_ENTER: {

                int status;

                // Input permission mode
                status = read_line_with_tab(
                    chmod_win,
                    mode_y,
                    10,
                    win_w - 12,
                    mode_input,
                    sizeof(mode_input),
                    NULL,
                    0);

                if (status == 0) {

                    chmod_win = recreate_menu_win(chmod_win);

                    if (chmod_win == NULL)
                        return;

                    break;
                }

                if (status == -1)
                    break;

                // Validate permission mode
                mode_t temp_mode;

                if (!parse_mode(mode_input, 0, &temp_mode)) {

                    show_status(
                        chmod_win,
                        win_w,
                        status_y,
                        "Invalid mode. Example: 755 or u+x");

                    sleep(2);
                    break;
                }

                // Load directory items for Tab completion
                int max_name_len = 0;

                int n_items = load_current_dir_items(
                    items,
                    CD_MAX_ITEMS,
                    &max_name_len);

                if (n_items < 0)
                    n_items = 0;

                // Input target path
                status = read_line_with_tab(
                    chmod_win,
                    path_y,
                    10,
                    win_w - 12,
                    path,
                    sizeof(path),
                    items,
                    n_items);

                if (status == 0) {

                    chmod_win = recreate_menu_win(chmod_win);

                    if (chmod_win == NULL)
                        return;

                    break;
                }

                if (status == -1)
                    break;

                if (strlen(path) == 0) {

                    show_status(
                        chmod_win,
                        win_w,
                        status_y,
                        "Please enter a target path.");

                    sleep(2);
                    break;
                }

                // Display execution result
                endwin();

                printf("\n[실행할 명령어]: chmod %s \"%s\"\n",
                       mode_input, path);

                printf("----------------------------------------\n");

                change_permission(path, mode_input);

                printf("----------------------------------------\n");

                printf("계속하려면 Enter를 누르세요...");

                fflush(stdout);

                getchar();

                // Return to ncurses mode
                refresh();

                chmod_win = recreate_menu_win(chmod_win);

                if (chmod_win == NULL)
                    return;

                break;
            }

            case 27:

                delwin(chmod_win);
                return;
        }
    }

    delwin(chmod_win);
}
