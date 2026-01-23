#include "formatting.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

// ANSI Colors
#define CLR_RESET "\033[0m"
#define CLR_DIR "\033[1;34m" // Bold Blue
#define CLR_EXE "\033[1;32m" // Bold Green
#define CLR_LNK "\033[1;35m" // Bold Magenta
#define CLR_CHR "\033[1;33m" // Yellow (device)
#define CLR_BLK "\033[1;33m"
#define CLR_SOCK "\033[1;36m" // Cyan
#define CLR_FIFO "\033[33m"   // Dark Yellow/Orange

static const char *get_color(const FileInfo *f)
{
    if (S_ISDIR(f->stats.st_mode))
        return CLR_DIR;
    if (S_ISLNK(f->stats.st_mode))
        return CLR_LNK;
    if (S_ISCHR(f->stats.st_mode))
        return CLR_CHR;
    if (S_ISBLK(f->stats.st_mode))
        return CLR_BLK;
    if (S_ISFIFO(f->stats.st_mode))
        return CLR_FIFO;
    if (S_ISSOCK(f->stats.st_mode))
        return CLR_SOCK;
    if (f->stats.st_mode & S_IXUSR)
        return CLR_EXE;
    return "";
}

void format_size(off_t size, char *buffer)
{
    const char *units[] = {"B", "K", "M", "G", "T", "P"};
    int i = 0;
    double dsize = (double)size;

    while (dsize >= 1024 && i < 5) {
        dsize /= 1024;
        i++;
    }

    if (i == 0) {
        sprintf(buffer, "%lldB", (long long)size);
    } else {
        // If < 10, show one decimal: 4.2M
        // If >= 10, show no decimal: 14M
        if (dsize < 10) {
            sprintf(buffer, "%.1f%s", dsize, units[i]);
        } else {
            sprintf(buffer, "%.0f%s", dsize, units[i]);
        }
    }
}

static void print_long_format(FileList *list, const LsOptions *options)
{
    // 1. Calculate widths
    int w_nlink = 0, w_user = 0, w_group = 0, w_size = 0;

    for (size_t i = 0; i < list->count; i++) {
        FileInfo *f = list->files[i];

        char tmp[32];
        sprintf(tmp, "%d", (int)f->stats.st_nlink);
        int len_nlink = strlen(tmp);
        if (len_nlink > w_nlink)
            w_nlink = len_nlink;

        int len_user = strlen(f->owner_name);
        if (len_user > w_user)
            w_user = len_user;

        int len_group = strlen(f->group_name);
        if (len_group > w_group)
            w_group = len_group;

        char size_buf[32];
        if (options->human_readable) {
            format_size(f->stats.st_size, size_buf);
        } else {
            sprintf(size_buf, "%lld", (long long)f->stats.st_size);
        }
        int len_size = strlen(size_buf);
        if (len_size > w_size)
            w_size = len_size;
    }

    // 2. Print total blocks (standard ls behavior)
    long long total_blocks = 0;
    for (size_t i = 0; i < list->count; i++) {
        total_blocks += list->files[i]->stats.st_blocks;
    }
    // st_blocks is usually 512-byte blocks. ls output usually in 1k blocks?
    // POSIX says 512. GNU ls strict defaults to 1024 unless POSIXLY_CORRECT.
    // We'll just print 512-byte block count equivalent / 2 for 1k blocks roughly
    printf("total %lld\n", total_blocks / 2); // Approximation for standard ls "total" line

    // 3. Print entries
    bool use_color = isatty(STDOUT_FILENO);
    char time_buf[64];

    for (size_t i = 0; i < list->count; i++) {
        FileInfo *f = list->files[i];

        // Format time: "Mmm dd HH:MM" usually
        // If older than 6 months, usually "Mmm dd  YYYY"
        const struct tm *tm_info = localtime(&f->stats.st_mtime);
        strftime(time_buf, sizeof(time_buf), "%b %d %H:%M", tm_info);

        char size_buf[32];
        if (options->human_readable) {
            format_size(f->stats.st_size, size_buf);
        } else {
            sprintf(size_buf, "%lld", (long long)f->stats.st_size);
        }

        printf("%s %*d %-*s %-*s %*s %s ",
               f->permission_str,
               w_nlink,
               (int)f->stats.st_nlink,
               w_user,
               f->owner_name,
               w_group,
               f->group_name,
               w_size,
               size_buf,
               time_buf);

        if (use_color) {
            printf("%s%s%s", get_color(f), f->name, CLR_RESET);
        } else {
            printf("%s", f->name);
        }

        if (f->link_target) {
            printf(" -> %s", f->link_target);
        }
        printf("\n");
    }
}

static void print_grid_format(FileList *list)
{
    if (list->count == 0)
        return;

    struct winsize w;
    int term_width = 80;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) != -1) {
        term_width = w.ws_col;
    }

    int max_len = 0;
    for (size_t i = 0; i < list->count; i++) {
        int len = strlen(list->files[i]->name);
        if (len > max_len)
            max_len = len;
    }

    // Add padding (2 spaces)
    int col_width = max_len + 2;
    int cols = term_width / col_width;
    if (cols < 1)
        cols = 1;

    int rows = (list->count + cols - 1) / cols;
    bool use_color = isatty(STDOUT_FILENO);

    /*
     * ls usually sorts down columns, not across rows.
     * Row 0: File 1   File 4   File 7
     * Row 1: File 2   File 5   File 8
     */
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int idx = c * rows + r;
            if (idx < (int)list->count) {
                const FileInfo *f = list->files[idx];
                const char *color = use_color ? get_color(f) : "";
                const char *reset = use_color ? CLR_RESET : "";

                // We need to print entry and then pad with spaces to col_width
                // BUT ANSI codes don't count towards width!
                printf("%s%s%s", color, f->name, reset);

                // Calculate padding manually
                int printed_len = strlen(f->name);
                for (int p = printed_len; p < col_width; p++) {
                    putchar(' ');
                }
            }
        }
        printf("\n");
    }
}

void print_files(FileList *list, const LsOptions *options)
{
    if (options->show_details) {
        print_long_format(list, options);
    } else {
        print_grid_format(list);
    }
}
