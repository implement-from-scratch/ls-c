#ifndef FILESYSTEM_DIR_OPS_H
#define FILESYSTEM_DIR_OPS_H

#include "file_info.h"

#include <stdbool.h>

typedef struct {
    bool recursive;
    bool show_hidden;
    bool show_details; // -l
    bool reverse_sort;
    bool time_sort;
    bool human_readable;
} LsOptions;

/**
 * Represents a list of files found in a directory.
 */
typedef struct {
    FileInfo **files;
    size_t count;
    size_t capacity;
} FileList;

/**
 * Reads a directory and returns a populated FileList.
 * Handles recursion printing if necessary (though recursion
 * logic might be split between main/print/read logic).
 *
 * In this design, read_directory typically just reads one level.
 */
FileList *read_directory(const char *path, bool show_hidden);

/**
 * Frees the FileList and all contained FileInfo structs.
 */
void free_file_list(FileList *list);

/**
 * Helper to add a file to list.
 */
void add_file_to_list(FileList *list, FileInfo *info);

#endif // FILESYSTEM_DIR_OPS_H
