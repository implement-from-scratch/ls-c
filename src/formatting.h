#ifndef FILESYSTEM_FORMATTING_H
#define FILESYSTEM_FORMATTING_H

#include "dir_ops.h"

/**
 * Prints the list of files to stdout according to options.
 * Handles -l (long format), -h (human readable), and grid layout.
 */
void print_files(FileList *list, const LsOptions *options);

/**
 * Formats a size in bytes to a human readable string (e.g. "1.2M").
 * Buffer should be at least 16 chars.
 */
void format_size(off_t size, char *buffer);

#endif // FILESYSTEM_FORMATTING_H
