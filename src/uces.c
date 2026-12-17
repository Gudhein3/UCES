#include <stdbool.h>
#include "uces.h"

u8 *read_file(const char *filename, size_t *_Nullable size) {
    FILE *fptr = fopen(filename, "rb");
    if (!fptr) return NULL;
    size_t _size;
    fseek(fptr, 0, SEEK_END);
    _size = ftell(fptr);
    fseek(fptr, 0, SEEK_SET);
    u8 *buf = malloc(_size);
    if (!buf) {
        fclose(fptr);
        return NULL;
    }
    fread(buf, _size, 1, fptr);
    fclose(fptr);
    if (size) *size = _size;
    return buf;
}

// Returns -1 if an error happened.
size_t get_file_size(const char *filename) {
    FILE *fptr = fopen(filename, "rb");
    if (!fptr) return -1;
    size_t size;
    fseek(fptr, 0, SEEK_END);
    size = ftell(fptr);
    fclose(fptr);
    return size;
}

// TODO: Linux-specific
#define __USE_POSIX199309
#include <time.h>

u64 get_nanoseconds() {
    struct timespec tp;
    clock_gettime(CLOCK_REALTIME, &tp);
    return (u64)tp.tv_sec * (u64)1000000000 + (u64)tp.tv_nsec;
}
