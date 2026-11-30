#include "main.h"
#include <ctype.h>

typedef struct {
    const char *name;
    const char *description;
    const char *synopsis;
    const char *options;
    const char *example;
    const char *controls;
} ManPage;

/* Keep the options and controls in sync with the command handlers in lib/. */
static const ManPage man_pages[] = {
    {"ls", "List files and directories in the current directory.",
     "ls [-lah]",
     "-l  Show details.\n-a  Include hidden entries.\n"
     "-h  Display sizes in readable units with the detailed view.",
     "ls -lah",
     "Space toggles an option. -l and -h are selected initially."},
    {"cd", "Change the current directory.",
     "cd DIRECTORY", NULL,
     "cd ..",
     "Enter a path. Tab completes a path from the current directory list."},
    {"pwd", "Print the absolute path of the current directory.",
     "pwd", NULL, "pwd",
     "Select pwd and press Enter to print the path."},
    {"cp", "Copy a regular file.",
     "cp SOURCE DEST", NULL,
     "cp notes.txt backup/",
     "Enter the source, then a new file path or an existing destination directory."},
    {"mkdir", "Create a directory.",
     "mkdir DIRECTORY", NULL,
     "mkdir notes",
     "Enter the name or path of the new directory."},
    {"rmdir", "Remove an empty directory.",
     "rmdir DIRECTORY", NULL,
     "rmdir notes",
     "Enter the path of an empty directory."},
    {"mv", "Move or rename a file or directory.",
     "mv SOURCE DEST", NULL,
     "mv draft.txt final.txt",
     "Enter the source, then the destination directory or new name."},
    {"rm", "Remove a file after confirmation.",
     "rm FILE", NULL,
     "rm old.txt",
     "Enter the path, then press y to confirm deletion."},
    {"echo", "Write text to standard output.",
     "echo [-n] [TEXT]",
     "-n  Omit the newline after the text.",
     "echo -n Hello",
     "Space toggles -n. Enter the text in the Text field."},
    {"grep", "Find lines that contain a text keyword.",
     "grep [-ncir] KEYWORD PATH",
     "-n  Include line numbers.\n-c  Print the matching line count per file.\n"
     "-i  Ignore letter case.\n-r  Search inside subdirectories.",
     "grep -n -i hello notes.txt",
     "Choose options, then enter the keyword and file or directory path."},
    {"find", "List paths under a starting path and optionally filter by name.",
     "find PATH [-name PATTERN]",
     "-name PATTERN  Match the entry name using a wildcard pattern.",
     "find . -name '*.txt'",
     "-name is selected initially. Enter a pattern such as *.txt in the name field."},
    {"cat", "Display the contents of a file.",
     "cat FILE", NULL,
     "cat notes.txt",
     "Enter the file path and press Enter to display its contents."},
    {"head", "Display the first lines of a file.",
     "head [-n N] FILE",
     "-n N  Show the first N lines. The default is 10.",
     "head -n 3 notes.txt",
     "Enter a file path and line count. Leave the count empty for the default."},
    {"tail", "Display the last lines of a file.",
     "tail [-n N] FILE",
     "-n N  Show the last N lines. The default is 10.",
     "tail -n 3 notes.txt",
     "Enter a file path and line count. Leave the count empty for the default."},
    {"who", "List logged-in users from the system login records.",
     "who", NULL, "who",
     "Select who to show the user, terminal, login time and available host information."},
    {"ps", "Display running processes.",
     "ps [aux]",
     "a  Include other users' processes within the terminal selection.\n"
     "u  Show user, CPU and memory details.\n"
     "x  Also include processes without a controlling terminal.",
     "ps aux",
     "Space toggles a, u and x independently. execvp() runs the installed ps command."},
    {"chmod", "Change file or directory permissions.",
     "chmod MODE PATH",
     "MODE can be three octal digits (755) or a symbolic mode (u+rw, a-x).\n"
     "Use u/g/o/a with +, - or = and permission letters r, w and x.",
     "chmod u+rw notes.txt",
     "Enter the permission mode and the path."},
    {"man", "Read or search command manuals for this project.",
     "man [1] NAME\nman -k KEYWORD",
     "1   Open a command manual in section 1.\n"
     "-k  Find a keyword in command names or summaries, ignoring case.",
     "man 1 ls\nman -k file",
     "Select a document or press / to enter a query. An empty query restores the list."}
};

enum { MAN_PAGE_COUNT = sizeof(man_pages) / sizeof(man_pages[0]) };

static const char *lookup_man(char *input, const ManPage **page,
                              int *matches, int *match_count);
static int draw_man_page(WINDOW *win, const ManPage *page, int top,
                         int visible_rows, int text_width);
static int contains_keyword(const char *text, const char *keyword);

void run_man(void) {
    WINDOW *man_win = recreate_menu_win(NULL);
    const ManPage *page = NULL;
    const char *status = "";
    int matches[MAN_PAGE_COUNT];
    int match_count = MAN_PAGE_COUNT;
    int selected = 0;
    int first = 0;
    int top = 0;

    for (int i = 0; i < MAN_PAGE_COUNT; ++i) {
        matches[i] = i;
    }

    while (man_win != NULL) {
        int win_height, win_width;
        getmaxyx(man_win, win_height, win_width);
        werase(man_win);

        if (win_height < 8 || win_width < 24) {
            mvwaddnstr(man_win, 0, 0, "Resize terminal or Esc", win_width);
            int key = wgetch(man_win);
            if (key == 27 || key == 'q' || key == ERR) {
                break;
            }
            if (key == KEY_RESIZE) {
                man_win = recreate_menu_win(man_win);
                top = 0;
            }
            continue;
        }

        int text_width = win_width - 6;
        int visible_rows = win_height - 5;
        int max_top = 0;
        box(man_win, 0, 0);

        if (page != NULL) {
            mvwprintw(man_win, 0, 4, " %.*s(1) ", win_width - 10, page->name);
            max_top = draw_man_page(man_win, page, top, visible_rows, text_width);
            mvwaddnstr(man_win, win_height - 3, 3,
                       "Up/Down: scroll | PgUp/PgDn: page", text_width);
            mvwaddnstr(man_win, win_height - 2, 3,
                       "Space: next page | Esc/q: back", text_width);
        } else {
            mvwaddstr(man_win, 0, 4, " Manual (MAN) ");
            if (selected < first) {
                first = selected;
            } else if (selected >= first + visible_rows) {
                first = selected - visible_rows + 1;
            }

            mvwaddnstr(man_win, 1, 3, status, text_width);

            for (int row = 0; row < visible_rows && first + row < match_count; ++row) {
                int index = first + row;
                const ManPage *item = &man_pages[matches[index]];
                char label[256];
                snprintf(label, sizeof(label), "%-5s %s",
                         item->name, item->description);

                if (index == selected) {
                    wattron(man_win, A_REVERSE);
                }
                mvwaddnstr(man_win, row + 2, 3, label, text_width);
                if (index == selected) {
                    wattroff(man_win, A_REVERSE);
                }
            }

            mvwaddnstr(man_win, win_height - 3, 3,
                       "/: search | Enter: open", text_width);
            mvwaddnstr(man_win, win_height - 2, 3,
                       "Up/Down: move | Esc/q: back", text_width);
        }

        wrefresh(man_win);

        int key = wgetch(man_win);
        if (key == ERR) {
            break;
        }
        if (key == KEY_RESIZE) {
            man_win = recreate_menu_win(man_win);
            top = 0;
            continue;
        }
        if (key == 27 || key == 'q') {
            if (page == NULL) {
                break;
            }
            page = NULL;
            continue;
        }

        if (page != NULL) {
            if (key == KEY_UP) {
                --top;
            } else if (key == KEY_DOWN || key == '\n' || key == KEY_ENTER) {
                ++top;
            } else if (key == KEY_PPAGE) {
                top -= visible_rows;
            } else if (key == KEY_NPAGE || key == ' ') {
                top += visible_rows;
            }

            if (top < 0) {
                top = 0;
            } else if (top > max_top) {
                top = max_top;
            }
        } else if (key == '/') {
            char input[128];
            mvwaddnstr(man_win, win_height - 3, 3,
                       "NAME / 1 NAME / -k WORD", text_width);
            mvwaddstr(man_win, win_height - 2, 3, "man > ");

            int result = read_line_with_tab(man_win, win_height - 2, 9,
                                            win_width - 10, input, sizeof(input),
                                            NULL, 0);
            if (result == 1) {
                status = lookup_man(input, &page, matches, &match_count);
                selected = 0;
                first = 0;
                top = 0;
            } else if (result != -1) {
                man_win = recreate_menu_win(man_win);
            }
        } else if (match_count > 0) {
            if (key == '\n' || key == KEY_ENTER) {
                page = &man_pages[matches[selected]];
                top = 0;
            } else if (key == KEY_UP) {
                --selected;
            } else if (key == KEY_DOWN) {
                ++selected;
            } else if (key == KEY_PPAGE) {
                selected -= visible_rows;
            } else if (key == KEY_NPAGE) {
                selected += visible_rows;
            }

            if (selected < 0) {
                selected = 0;
            } else if (selected >= match_count) {
                selected = match_count - 1;
            }
        }
    }

    if (man_win != NULL) {
        delwin(man_win);
    }
}

static const char *lookup_man(char *input, const ManPage **page,
                              int *matches, int *match_count) {
    char *query = input;
    while (*query == ' ') {
        ++query;
    }

    size_t length = strlen(query);
    while (length > 0 && query[length - 1] == ' ') {
        query[--length] = '\0';
    }

    if (query[0] == 'm' && query[1] == 'a' && query[2] == 'n' && query[3] == ' ') {
        query += 4;
        while (*query == ' ') {
            ++query;
        }
    }

    if (*query == '\0' ||
        (query[0] == '-' && query[1] == 'k' &&
         (query[2] == ' ' || query[2] == '\0'))) {
        const char *keyword = "";

        if (*query != '\0') {
            keyword = query + 2;
            while (*keyword == ' ') {
                ++keyword;
            }
            if (*keyword == '\0') {
                return "Enter a keyword after -k.";
            }
        }

        *match_count = 0;
        for (int i = 0; i < MAN_PAGE_COUNT; ++i) {
            if (contains_keyword(man_pages[i].name, keyword) ||
                contains_keyword(man_pages[i].description, keyword)) {
                matches[(*match_count)++] = i;
            }
        }

        return *match_count > 0 ? "" : "No matching manual pages.";
    }

    size_t section_length = 0;
    while (query[section_length] >= '0' && query[section_length] <= '9') {
        ++section_length;
    }

    if (section_length > 0 &&
        (query[section_length] == ' ' || query[section_length] == '\0')) {
        if (section_length != 1 || query[0] != '1') {
            return "This manual covers section 1 (commands).";
        }

        query += section_length;
        while (*query == ' ') {
            ++query;
        }
        if (*query == '\0') {
            return "Enter a command name after 1.";
        }
    }

    for (int i = 0; i < MAN_PAGE_COUNT; ++i) {
        const char *name = man_pages[i].name;
        size_t j = 0;

        while (name[j] != '\0' && name[j] == query[j]) {
            ++j;
        }
        if (name[j] == '\0' && query[j] == '\0') {
            *page = &man_pages[i];
            return "";
        }
    }

    return "No manual page for that command.";
}

static int draw_man_page(WINDOW *win, const ManPage *page, int top,
                         int visible_rows, int text_width) {
    const char *sections[] = {
        "NAME", page->description, "",
        "SYNOPSIS", page->synopsis, "",
        "OPTIONS AND NOTES", page->options ? page->options : "No options.", "",
        "EXAMPLE", page->example,
        "", "TUI", page->controls
    };

    int row = 0;

    /* Like more01.c, display only the visible lines before waiting for a key. */
    for (size_t i = 0; i < sizeof(sections) / sizeof(sections[0]); ++i) {
        const char *line = sections[i];

        do {
            int remaining = 0;
            while (line[remaining] != '\n' && line[remaining] != '\0') {
                ++remaining;
            }

            do {
                int length = remaining;
                if (length > text_width) {
                    length = text_width;
                    while (length > 0 && line[length] != ' ') {
                        --length;
                    }
                    if (length == 0) {
                        length = text_width;
                    }
                }

                if (row >= top && row < top + visible_rows) {
                    mvwaddnstr(win, 2 + row - top, 3, line, length);
                }

                ++row;
                line += length;
                remaining -= length;

                while (remaining > 0 && *line == ' ') {
                    ++line;
                    --remaining;
                }
            } while (remaining > 0);

            if (*line == '\n') {
                ++line;
            }
        } while (*line != '\0');
    }

    return row > visible_rows ? row - visible_rows : 0;
}

/* The lecture's get_ok_char() example uses tolower() before comparison. */
static int contains_keyword(const char *text, const char *keyword) {
    if (*keyword == '\0') {
        return 1;
    }

    for (; *text != '\0'; ++text) {
        size_t i = 0;

        while (keyword[i] != '\0' && text[i] != '\0' &&
               tolower((unsigned char)text[i]) ==
               tolower((unsigned char)keyword[i])) {
            ++i;
        }

        if (keyword[i] == '\0') {
            return 1;
        }
    }

    return 0;
}