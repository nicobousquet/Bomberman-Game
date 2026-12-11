#ifndef MISC_H
#define MISC_H

#include <stddef.h>
#include <stdio.h>

/**
 * @brief Print an error message on stderr and exit.
 * @param s The error message format string.
 * @param ... Additional arguments for the error message.
 */
void error(const char *s, ...);

/**
 * @brief Read exactly `size` bytes from a save file into `value`.
 * @return 1 on success, 0 if the file ended early or could not be read.
 */
int read_value(FILE *file, void *value, size_t size);

/** Bytes taken by an int in a save file. */
#define SAVED_INT_SIZE 4

/**
 * @brief Write an int in a save file the same way on every machine: on
 * SAVED_INT_SIZE bytes, low byte first, in two's complement.
 */
void write_int(FILE *file, int value);

/**
 * @brief Read an int written by write_int.
 * @return 1 on success, 0 if the file ended early or could not be read.
 */
int read_int(FILE *file, int *value);

/**
 * @brief malloc that never returns NULL: the program stops with a message if
 * memory runs out.
 */
void *xmalloc(size_t size);

/**
 * @brief calloc that never returns NULL: the program stops with a message if
 * memory runs out.
 */
void *xcalloc(size_t count, size_t size);

#endif /* MISC_H */
