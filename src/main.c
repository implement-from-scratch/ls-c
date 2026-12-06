#include "dir_ops.h"
#include "formatting.h"
#include "sorting.h"

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Returns 0 on success, 1 if the path or any entry under it could not be read.
static int process_path(const char *path, const LsOptions *options);

static void usage(const char *progname)
{
    fprintf(stderr, "Usage: %s [-larthR] [file...]\n", progname);
    exit(EXIT_FAILURE);
}

int main(int argc, char **argv)
{
    LsOptions options = {0};
    int opt;
    int status = 0;

    while ((opt = getopt(argc, argv, "larthR")) != -1) {
        switch (opt) {
            case 'l':
                options.show_details = true;
                break;
            case 'a':
                options.show_hidden = true;
                break;
            case 'r':
                options.reverse_sort = true;
                break;
            case 't':
                options.time_sort = true;
                break;
            case 'h':
                options.human_readable = true;
                break;
            case 'R':
                options.recursive = true;
                break;
            default:
                usage(argv[0]);
        }
    }

    // If no args left, default to current directory "."
    if (optind == argc) {
        status |= process_path(".", &options);
    } else {
        // Process all remaining arguments
        // If multiple paths, we usually print headers "dir:"
        bool print_prefix = (argc - optind) > 1;

        for (int i = optind; i < argc; i++) {
            if (print_prefix) {
                printf("%s:\n", argv[i]);
            }
            status |= process_path(argv[i], &options);
            if (i < argc - 1) {
                printf("\n"); // Sep between args
            }
        }
    }

    // Like POSIX ls, exit with a non-zero status if any operand failed.
    return status == 0 ? EXIT_SUCCESS : 2;
}

static int process_path(const char *path, const LsOptions *options)
{
    // 1. Stat the path to see if it is a directory or file
    // Note: ls -l usually lstats symlinks. If arg is a symlink to dir, ls -l lists the link.
    // ls (no flags) usually lists the contents of the dir pointed to.

    struct stat st;
    if (stat(path, &st) == -1) {
        perror(path);
        return 1;
    }

    // If it's a file (or we are treating it as one)...
    if (!S_ISDIR(st.st_mode)) {
        // Create a dummy list with 1 item
        FileList *list = calloc(1, sizeof(FileList));
        FileInfo *info = create_file_info(path, path); // name is path here roughly
        // Ideally name should be basename if we wanted to be perfect
        if (!list || !info) {
            free(list);
            free_file_info(info);
            return 1;
        }
        add_file_to_list(list, info);
        print_files(list, options);
        free_file_list(list);
        return 0;
    }

    // It's a directory
    FileList *list = read_directory(path, options->show_hidden);
    if (!list) {
        return 1; // Directory op failed (permission, etc)
    }

    sort_files(list, options);
    print_files(list, options);

    int status = 0;

    if (options->recursive) {
        for (size_t i = 0; i < list->count; i++) {
            FileInfo *f = list->files[i];
            if (S_ISDIR(f->stats.st_mode)) {
                // Skip . and ..
                if (strcmp(f->name, ".") == 0 || strcmp(f->name, "..") == 0) {
                    continue;
                }

                printf("\n%s:\n", f->path);
                status |= process_path(f->path, options);
            }
        }
    }

    free_file_list(list);
    return status;
}
