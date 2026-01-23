#include "formatting.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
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

static const char *get_color(const FileInfo *file_info)
{
    if (S_ISDIR(file_info->stats.st_mode)) {
        return CLR_DIR;
    }
    if (S_ISLNK(file_info->stats.st_mode)) {
        return CLR_LNK;
    }
    if (S_ISCHR(file_info->stats.st_mode)) {
        return CLR_CHR;
    }
    if (S_ISBLK(file_info->stats.st_mode)) {
        return CLR_BLK;
    }
    if (S_ISFIFO(file_info->stats.st_mode)) {
        return CLR_FIFO;
    }
    if (S_ISSOCK(file_info->stats.st_mode)) {
        return CLR_SOCK;
    }
    if (file_info->stats.st_mode & S_IXUSR) {
        return CLR_EXE;
    }
    return "";
}

void format_size(off_t size, char *buffer)
{
    const char *units[] = {"B", "K", "M", "G", "T", "P"};
    int unit_idx = 0;
    double dsize = (double)size;

    while (dsize >= 1024 && unit_idx < 5) {
        dsize /= 1024;
        unit_idx++;
    }

    if (unit_idx == 0) {
        sprintf(buffer, "%lldB", (long long)size);
    } else {
        // If < 10, show one decimal: 4.2M
        // If >= 10, show no decimal: 14M
        if (dsize < 10) {
            sprintf(buffer, "%.1f%s", dsize, units[unit_idx]);
        } else {
            sprintf(buffer, "%.0f%s", dsize, units[unit_idx]);
        }
    }
}

typedef struct {
    int w_nlink;
    int w_user;
    int w_group;
    int w_size;
} ColumnWidths;

static void calculate_widths(FileList *list, const LsOptions *options, ColumnWidths *widths)
{
    widths->w_nlink = 0;
    widths->w_user = 0;
    widths->w_group = 0;
    widths->w_size = 0;

    for (size_t i = 0; i < list->count; i++) {
        FileInfo *f = list->files[i];

        char tmp[32];
        sprintf(tmp, "%d", (int)f->stats.st_nlink);
        int len_nlink = (int)strlen(tmp);
        if (len_nlink > widths->w_nlink) {
            widths->w_nlink = len_nlink;
        }

        int len_user = (int)strlen(f->owner_name);
        if (len_user > widths->w_user) {
            widths->w_user = len_user;
        }

        int len_group = (int)strlen(f->group_name);
        if (len_group > widths->w_group) {
            widths->w_group = len_group;
        }

        char size_buf[32];
        if (options->human_readable) {
            format_size(f->stats.st_size, size_buf);
        } else {
            sprintf(size_buf, "%lld", (long long)f->stats.st_size);
        }
        int len_size = (int)strlen(size_buf);
        if (len_size > widths->w_size) {
            widths->w_size = len_size;
        }
    }
}

static void
print_long_entry(FileInfo *f, const LsOptions *options, const ColumnWidths *widths, bool use_color)
{
    char time_buf[64];
    struct tm tm_info;
    if (localtime_r(&f->stats.st_mtime, &tm_info) == NULL) {
        strcpy(time_buf, "unknown");
    } else {
        if (strftime(time_buf, sizeof(time_buf), "%b %d %H:%M", &tm_info) == 0) {
            strcpy(time_buf, "unknown");
        }
    }

    char size_buf[32];
    if (options->human_readable) {
        format_size(f->stats.st_size, size_buf);
    } else {
        sprintf(size_buf, "%lld", (long long)f->stats.st_size);
    }

    printf("%s %*d %-*s %-*s %*s %s ",
           f->permission_str,
           widths->w_nlink,
           (int)f->stats.st_nlink,
           widths->w_user,
           f->owner_name,
           widths->w_group,
           f->group_name,
           widths->w_size,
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
    if (putchar('\n') == EOF) {
        // Handle error or just ignore
    }
}

static void print_long_format(FileList *list, const LsOptions *options)
{
    ColumnWidths widths;
    calculate_widths(list, options, &widths);

    long long total_blocks = 0;
    for (size_t i = 0; i < list->count; i++) {
        total_blocks += list->files[i]->stats.st_blocks;
    }
    printf("total %lld\n", total_blocks / 2);

    bool use_color = (isatty(STDOUT_FILENO) != 0);

    for (size_t i = 0; i < list->count; i++) {
        print_long_entry(list->files[i], options, &widths, use_color);
    }
}

static void print_grid_format(FileList *list)
{
    if (list->count == 0) {
        return;
    }

    struct winsize window_size;
    int term_width = 80;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window_size) != -1) {
        term_width = (int)window_size.ws_col;
    }

    int max_len = 0;
    for (size_t i = 0; i < list->count; i++) {
        int name_len = (int)strlen(list->files[i]->name);
        if (name_len > max_len) {
            max_len = name_len;
        }
    }

    int col_width = max_len + 2;
    int cols = term_width / col_width;
    if (cols < 1) {
        cols = 1;
    }

    int rows = (int)((list->count + (size_t)cols - 1) / (size_t)cols);
    bool use_color = (isatty(STDOUT_FILENO) != 0);

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int idx = col * rows + row;
            if (idx < (int)list->count) {
                const FileInfo *file_info = list->files[idx];
                const char *color = use_color ? get_color(file_info) : "";
                const char *reset = use_color ? CLR_RESET : "";

                printf("%s%s%s", color, file_info->name, reset);

                int printed_len = (int)strlen(file_info->name);
                for (int pad = printed_len; pad < col_width; pad++) {
                    if (putchar(' ') == EOF) {
                        break;
                    }
                }
            }
        }
        if (putchar('\n') == EOF) {
            break;
        }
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
