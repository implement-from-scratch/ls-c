#ifndef FILESYSTEM_SORTING_H
#define FILESYSTEM_SORTING_H

#include "dir_ops.h"

/**
 * Sorts the file list in place based on the provided options.
 * Handles -t (time), -r (reverse), and default lexical sort.
 */
void sort_files(FileList *list, const LsOptions *options);

#endif // FILESYSTEM_SORTING_H
