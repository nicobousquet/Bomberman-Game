#include "../include/misc.h"
#include <stdarg.h>
#include <stdint.h>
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

void write_int(FILE *file, int value) {
    uint32_t bits = (uint32_t) value; // two's complement, whatever the machine
    unsigned char bytes[SAVED_INT_SIZE];

    for (int i = 0; i < SAVED_INT_SIZE; i++) {
        bytes[i] = (unsigned char) (bits >> (8 * i));
    }

    fwrite(bytes, sizeof(bytes), 1, file);
}

int read_int(FILE *file, int *value) {
    unsigned char bytes[SAVED_INT_SIZE];

    if (!read_value(file, bytes, sizeof(bytes))) {
        return 0;
    }

    uint32_t bits = 0;

    for (int i = 0; i < SAVED_INT_SIZE; i++) {
        bits |= (uint32_t) bytes[i] << (8 * i);
    }

    // Back from two's complement without relying on the implementation-defined
    // conversion of a too large unsigned value.
    *value = bits <= INT32_MAX ? (int) bits : (int) (bits - INT32_MAX - 1) + INT32_MIN;

    return 1;
}
