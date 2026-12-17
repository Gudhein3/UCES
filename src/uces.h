#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../iprof-nogl/prof.h"

#define _Nullable

// You can specify DBG when building via compiler flag "-DDBG={XXX}"
#ifndef DBG
#define DBG 1
#endif

#ifndef PROF
#define PROF 0
#endif

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef  int8_t  s8;
typedef  int16_t s16;
typedef  int32_t s32;
typedef  int64_t s64;

typedef float f32;
typedef double f64;

#define __STR0(x) #x
#define __STR(x) __STR0(x)

#define KIB(k, b) (k)*1024+(b)
#define MIB(m, b) KIB((m)*1024,b)
#define GIB(g, b) MIB((g)*1024,b)
#define MEMSIZE MIB(12, 0)

#define CSize_Fmt "%uGiB%uMib%uKiB%uB"
#define panic(fmt, ...) do {fprintf(stderr, "panic " __FILE__ "," __STR(__LINE__) ": " fmt"\n", __VA_ARGS__); abort();} while(0)
#define warning(fmt, ...) do {fprintf(stderr, "warning " __FILE__ "," __STR(__LINE__) ": " fmt"\n", __VA_ARGS__);} while(0)

#define CSIZE_FORMAT(c) ((c)/1024/1024/1024), (((c)/1024/1024)%1024), (((c)/1024)%1024), ((c)%1024)

#define NONES(n) ((1<<(n))-1)
#define SIGN_EXTEND(n, v) ((((v>>(n)-1))!=0?(NONES(32-(n))<<n):(0))|(v))

u8 *read_file(const char *filename, size_t *_Nullable size);
// Returns -1 if an error happened.
size_t get_file_size(const char *filename);
u64 get_nanoseconds();

static inline u32 swap_bytes32(u32 a) {
    return (((a) & 0xFF) << 24) | (((a >> 8) & 0xFF) << 16) | (((a >> 16) & 0xFF) << 8) | (((a >> 24) & 0xFF) << 0);
}
