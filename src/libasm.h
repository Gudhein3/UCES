#pragma once
#include "uces.h"
#include "da.h"
#include "cpu.h"
#include "strings.h"

#define INST_NOAR  1
#define INST_NOBR  2
#define INST_NOCR  4
#define INST_NOIMM 8

#define INST_AR    6
#define INST_STND  15

#define INST_R 0
#define INST_I 1
#define INST_P 2
#define INST_S 3

typedef struct {
    OpCode op;
    u16 flags;
    u8 enc;
    const char *name;
} AsmInst;

typedef struct {
    u8 *items;
    size_t count;
    size_t capacity;
} ByteArray;

typedef struct {
    const u8 *data;
    size_t size;
} Byte_View;

typedef enum {
    ASM_SYMBOL_LOCAL = 0,
    ASM_SYMBOL_GLOBAL = 1,
    ASM_SYMBOL_IMPORTED = 2
} SymbolType;

typedef struct {
    SymbolType type;
    String_View label; // Just slice it from the source code.
    u32 address;
} Symbol;

typedef struct {
    Symbol *items;
    size_t count, capacity;
} SymbolTable;

typedef struct {
    const char *srcfile;
    u32 lineno;
    String_View *line;
    SymbolTable *symbols;
    u32 address;
} AsmProp; // Assembler commonly propagated.

int parse_symbols(SymbolTable *table, const char *fn, u8 *data, size_t size);

extern const char *regnames[];
extern AsmInst asm_instructions[]; // Terminated with (AsmInst) {0, 0, NULL}
u32 asm_export_symbols(u32 address, const char *srcfile, String_View source_code, SymbolTable *table);
u32 assemble(u32 address, const char *srcfile, String_View source_code, ByteArray *output, SymbolTable *symbols_table);
int unassemble(Byte_View bin, String_Builder *sb);
