#include "../include/misc.h"
#include <SDL/SDL_image.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>

void error(const char *s, ...) {
    va_list ap;
    va_start(ap, s);

    vfprintf(stderr, s, ap);
    va_end(ap);
    exit(EXIT_FAILURE);
}

static void *check_allocation(void *memory, size_t size) {
    if (!memory && size > 0) {
        error("Out of memory (%lu bytes requested)\n", (unsigned long) size);
    }

    return memory;
}

void *xmalloc(size_t size) {
    return check_allocation(malloc(size), size);
}

void *xcalloc(size_t count, size_t size) {
    return check_allocation(calloc(count, size), count * size);
}

int read_value(FILE *file, void *value, size_t size) {
    return fread(value, size, 1, file) == 1;
}

SDL_Surface *image_load(const char *filename) {
    SDL_Surface *img = IMG_Load(filename);

    if (!img) {
        error("IMG_Load: %s\n", IMG_GetError());
    }

    return img;
}
