#ifndef MISC_H
#define MISC_H

#include <SDL/SDL.h>

/**
 * @brief Print an error message on stderr and exit.
 * @param s The error message format string.
 * @param ... Additional arguments for the error message.
 */
void error(const char *s, ...);

/**
 * @brief Load an image from the specified filename.
 * @param filename The path to the image file.
 * @return The loaded SDL surface.
 * @note If the image loading fails, it raises an error.
 */
SDL_Surface *image_load(const char *filename);

/**
 * @brief Read exactly `size` bytes from a save file into `value`.
 * @return 1 on success, 0 if the file ended early or could not be read.
 */
int read_value(FILE *file, void *value, size_t size);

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
