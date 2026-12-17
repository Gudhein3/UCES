#include "libasm.h"
#include <assert.h>
#include <errno.h>

const char *regnames[] = {
    "zero",
    "pc",
    "ra",
    "sp",
    "fp",
    "gv",
    "rv",
    "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "a8",
    "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10",
    "t0", "t1", "t2", "t3", "t4"
};

#define DEBUG 0

AsmInst asm_instructions[] = { // Terminated with (AsmInst) {0, 0, NULL}
    { OP_ADD,   0,         INST_R,        "add"   },
    { OP_SUB,   0,         INST_R,        "sub"   },
    { OP_AND,   0,         INST_R,        "and"   },
    { OP_OR,    0,         INST_R,        "or"    },
    { OP_XOR,   0,         INST_R,        "xor"   },
    { OP_LDL,   0,         INST_P,        "ldl"   },
    { OP_LDH,   0,         INST_P,        "ldh"   },

    { OP_NEG,   INST_NOBR, INST_R,        "neg"   },
    { OP_NOT,   INST_NOBR, INST_R,        "not"   },
    { OP_DIV,   0,         INST_R,        "div"   },
    { OP_IDIV,  0,         INST_R,        "idiv"  },
    { OP_REM,   0,         INST_R,        "rem"   },
    { OP_IREM,  0,         INST_R,        "irem"  },
    { OP_MUL,   0,         INST_R,        "mul"   },
    { OP_IMUL,  0,         INST_R,        "imul"  },
    { OP_WR8,   INST_NOCR, INST_R,        "wr8"   },
    { OP_WR16,  INST_NOCR, INST_R,        "wr16"  },
    { OP_WR32,  INST_NOCR, INST_R,        "wr32"  },
    { OP_RD8,   INST_NOBR, INST_R,        "rd8"   },
    { OP_RD16,  INST_NOBR, INST_R,        "rd16"  },
    { OP_RD32,  INST_NOBR, INST_R,        "rd32"  },
    { OP_RDS8,  INST_NOBR, INST_R,        "rds8"  },
    { OP_RDS16, INST_NOBR, INST_R,        "rds16" },
    { OP_CMP,   0,         INST_R,        "cmp"   },
    { OP_MV,    INST_NOBR, INST_R,        "mv"    },
    { OP_MVE,   0,         INST_R,        "mve"   },
    { OP_MVO,   0,         INST_R,        "mvo"   },
    { OP_TSBI,  0,         INST_I,        "tsbi"  },
    { OP_TSI,   0,         INST_I,        "tsi"   },
    { OP_TSB,   0,         INST_R,        "tsb"   },
    { OP_TS,    0,         INST_R,        "ts"    },
    { OP_CALL,  INST_AR,   INST_R,        "call"  },
    { OP_CALLI, 0,         INST_S,        "calli" },
    { OP_JI,    0,         INST_S,        "ji"    },
    { OP_LSL,   0,         INST_R,        "lsl"   },
    { OP_LSR,   0,         INST_R,        "lsr"   },
    { OP_LSLI,  0,         INST_I,        "lsli"  },
    { OP_LSRI,  0,         INST_I,        "lsri"  },
    { OP_ANDI,  0,         INST_I,        "andi"  },
    { OP_ORI,   0,         INST_I,        "ori"   },
    { OP_ADDI,  0,         INST_I,        "addi"  },
    { OP_PREL,  0,         INST_P,        "prel"  },
    { OP_LDLX,  0,         INST_P,        "ldlx"  },
    { OP_LDHX,  0,         INST_P,        "ldhx"  },
    { OP_WRR32, 0,         INST_I,        "wrr32" },
    { OP_RDR32, 0,         INST_I,        "rdr32" },

    { OP_HLT,   INST_STND, INST_R,        "hlt"   },
    { OP_ECALL, INST_AR,   INST_R,        "ecall" },
    { OP_SRLD,  0,         INST_P,        "srld"  },
    { OP_SRWR,  0,         INST_P,        "srwr"  },
    { OP_DEBUG, INST_STND, INST_R,        "debug" },
    { OP_INT,   0,         INST_S,        "int"   },
    { OP_IRET,  INST_STND, INST_S,        "iret"  },
    { 0,        0,         0,             NULL    } // Terminator
};

#undef panic
#define panic(fmt, ...) do {fprintf(stderr, "%s:%d:\x1b[31mPanic at \""__FILE__":"__STR(__LINE__)"\" \x1b[0m: "fmt"\n", prop.srcfile, prop.lineno, __VA_ARGS__); abort();} while(0)

#undef warning
#define warning(fmt, ...) do {fprintf(stderr, "%s:%d:\x1b[33mWarning at \""__FILE__":"__STR(__LINE__)"\" \x1b[0m: "fmt"\n", prop.srcfile, prop.lineno, __VA_ARGS__); } while(0)

int parse_symbols(SymbolTable *table, const char *fn, u8 *data, size_t size) {
    if (size < 4 || memcmp(data, "UCST", 4) != 0) {
        fprintf(stderr, "Bad symbol table: %s\n", fn);
        return 2;
    }
    size -= 4;
    data += 4;
    while (size != 0) {
        Symbol sym;
        u32 number;
        memcpy(&number, data, 4);
        sym.label.size = number;
        size -= 4;
        data += 4;
        sym.label.data = malloc(sym.label.size);
        memcpy((char *)sym.label.data, data, sym.label.size);
        size -= sym.label.size;
        data += sym.label.size;
        memcpy(&number, data, 4);
        sym.address = number;
        size -= 4;
        data += 4;
        sym.type = ASM_SYMBOL_IMPORTED;
        da_append(table, sym);
    }
    return 0;
}

static int is_token_terminator(int ch) {
    char table[128] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0,
    };
    return ch < 128 && table[ch];
}

static String_View asm_chop_token(String_View *line) {
    sv_trim_left(line);
    if (line->size > 0) {
        if (!isspace(line->data[0]) && is_token_terminator(line->data[0])) {
            line->data++;
            line->size--;
            return (String_View) {
                .size = 1,
                .data = line->data - 1,
            };
        }
    }
    String_View token = sv_split_group(line, is_token_terminator);
    // Unchop the terminator.
    line->size++;
    line->data--;
    // TODO: Why do we have to do so?
    // Because I was lazy.
    return token;
}

static AsmInst *_Nullable asm_get_inst(String_View token) {
    for (size_t i = 0; i < sizeof(asm_instructions)/sizeof(*asm_instructions)-1; ++i) {
        if (sv_cmp_cstr(token, asm_instructions[i].name) == 0) return &asm_instructions[i];
    }
    return NULL;
}

static Symbol *_Nullable asm_get_symbol(SymbolTable table, String_View token) {
    for (size_t i = 0; i < table.count; ++i) {
        if (sv_cmp_sv(token, table.items[i].label) == 0) return &table.items[i];
    }
    return NULL;
}

static AsmInst *_Nullable asm_get_inst_by_op(OpCode op) {
    for (size_t i = 0; i < sizeof(asm_instructions)/sizeof(*asm_instructions)-1; ++i) {
        if (asm_instructions[i].op == op) return &asm_instructions[i];
    }
    return NULL;
}

static void asm_expect_token(AsmProp prop, const char *value) {
    String_View token = asm_chop_token(prop.line);
    if (sv_cmp_cstr(token, value))
        panic("Expected token \"%s\", but got \"%.*s\"", value, (int)token.size, token.data);
}

typedef enum {
    BINARY=2,
    OCTAL=8,
    DECIMAL=10,
    HEXADECIMAL=16,
} Base;

static u32 asm_parse_numeric(AsmProp prop, String_View token, Base base) {
    if (token.size < 1) {
        panic("Expected at least one digit in a number", 0);
    }
    u32 num = 0; // TODO: I am pretty sure there is a better solution that doesn't involve copy&pasting the same code 4 times. Unfortunately, I still haven't found it yet.
    switch (base) {
    case BINARY:
        for (size_t i = 0; i < token.size; ++i) {
            char c = token.data[i];
            if ('0' <= c && c <= '1')
                num = num * 2 + c - '0';
            else
                panic("Unexpected digit in a binary literal: '%c'(%02X)\n", c, c);
        }
        break;
    case OCTAL:
        for (size_t i = 0; i < token.size; ++i) {
            char c = token.data[i];
            if ('0' <= c && c <= '7')
                num = num * 8 + c - '0';
            else
                panic("Unexpected digit in an octal literal: '%c'(%02X)\n", c, c);
        }
        break;
    case DECIMAL:
        for (size_t i = 0; i < token.size; ++i) {
            char c = token.data[i];
            if (isdigit(c))
                num = num * 10 + c - '0';
            else
                panic("Unexpected digit in a decimal literal: '%c'(%02X)\n", c, c);
        }
        break;
    case HEXADECIMAL:
        for (size_t i = 0; i < token.size; ++i) {
            char c = token.data[i];
            if (isdigit(c))
                num = num * 16 + c - '0';
            else if (isxdigit(c) && isupper(c))
                num = num * 16 + c - 'A' + 10;
            else if (isxdigit(c))
                num = num * 16 + c - 'a' + 10;
            else
                panic("Unexpected digit in a hexadecimal literal: '%c'(%02X)\n", c, c);
        }
        break;
    default:
        assert(0 && "Unreachable: Base");
    }
    return num;
}

static u32 asm_parse_expr(AsmProp prop);

static u32 asm_parse_primary(AsmProp prop) {
    if (prop.line->size < 1)
        panic("Expected at least one symbol in an expression", 0);
    { // Try unary ops first.
        String_View modified_line = *prop.line;
        String_View token = asm_chop_token(&modified_line);
        if (token.size == 1) {
            switch (token.data[0]) {
            case '+':
                *prop.line = modified_line;
                return asm_parse_primary(prop);
            case '-':
                *prop.line = modified_line;
                return -asm_parse_primary(prop);
            case '!':
                *prop.line = modified_line;
                return !asm_parse_primary(prop);
            case '.':
                *prop.line = modified_line;
                return prop.address;
            case '~':
                *prop.line = modified_line;
                return 0xFFFFFFFF ^ asm_parse_primary(prop);
            }
        }
    }
    String_View token = asm_chop_token(prop.line);
    if (token.size == 0)
        panic("Empty token", 0);
    if (!sv_cmp_cstr(token, "(")) {
        u32 r = asm_parse_expr(prop);
        asm_expect_token(prop, ")");
        return r;
    }
    Symbol *symbol = asm_get_symbol(*prop.symbols, token);
    if (symbol) // Oh heck, it's a symbol
        return symbol->address;

    Base base = DECIMAL;
    if (token.data[0] == '#') { // Oh heck, it's a number with a predefined base.
        token.data++; token.size--;
        if (token.size == 0)
            panic("Empty token", 0);
        switch (token.data[0]) {
        case 'b':
            base = BINARY;
            token.data++; token.size--;
            break;
        case 'o':
            base = OCTAL;
            token.data++; token.size--;
            break;
        case 'd':
            token.data++; token.size--;
            break;
        case 'h':
            base = HEXADECIMAL;
            token.data++; token.size--;
            break;
        default:
            panic("Unknown number prefix: '%c'\n", token.data[0]);
        }
    }
    return asm_parse_numeric(prop, token, base);
}

static u32 asm_parse_e4(AsmProp prop) {
    u32 value = asm_parse_primary(prop);
    for (;;) {
        String_View modified_line = *prop.line;
        String_View token = asm_chop_token(&modified_line);
        if (token.size == 1) {
            switch (token.data[0]) {
            case '*':
                *prop.line = modified_line;
                value *= asm_parse_primary(prop);
                break;
            case '/':
                *prop.line = modified_line;
                value /= asm_parse_primary(prop);
                break;
            case '%':
                *prop.line = modified_line;
                value %= asm_parse_primary(prop);
                break;
            case '&':
                *prop.line = modified_line;
                value &= asm_parse_primary(prop);
                break;
            case '^':
                *prop.line = modified_line;
                value ^= asm_parse_primary(prop);
                break;
            default:
                goto end;
            }
        }
        else {
            break;
        }
    }
    end:
    return value;
}

static u32 asm_parse_e3(AsmProp prop) {
    u32 value = asm_parse_e4(prop);
    for (;;) {
        String_View modified_line = *prop.line;
        String_View token = asm_chop_token(&modified_line);
        if (token.size == 1) {
            switch (token.data[0]) {
            case '|':
                *prop.line = modified_line;
                value |= asm_parse_e4(prop);
                break;
            default:
                goto end;
            }
        }
        else {
            break;
        }
    }
    end:
    return value;
}

static u32 asm_parse_e2(AsmProp prop) {
    u32 value = asm_parse_e3(prop);
    for (;;) {
        String_View modified_line = *prop.line;
        String_View token = asm_chop_token(&modified_line);
        if (token.size == 1) {
            switch (token.data[0]) {
            case '+':
                *prop.line = modified_line;
                value += asm_parse_e3(prop);
                break;
            case '-':
                *prop.line = modified_line;
                value -= asm_parse_e3(prop);
                break;
            default:
                goto end;
            }
        }
        else {
            break;
        }
    }
    end:
    return value;
}

static u32 asm_parse_expr(AsmProp prop) {
    u32 value = asm_parse_e2(prop);
    for (;;) {
        String_View modified_line = *prop.line;
        String_View token = asm_chop_token(&modified_line);
        if (token.size == 1) {
            switch (token.data[0]) {
            case '<':
                *prop.line = modified_line;
                value <<= asm_parse_e2(prop);
                break;
            case '>':
                *prop.line = modified_line;
                value >>= asm_parse_e2(prop);
                break;
            default:
                goto end;
            }
        }
        else {
            break;
        }
    }
    end:
    return value;
}

static int asm_parse_reg(AsmProp prop) {
    String_View tok = asm_chop_token(prop.line);
    if (tok.size > 1 && tok.data[0] == 'x') {
        tok.size--;
        tok.data++;
        int i = asm_parse_numeric(prop, tok, DECIMAL);
        if (i > 0 && i < 32) return i;
        panic("Bad register name: \"%.*s\"", tok.size, tok.data);
    }
    for (size_t i = 0; i < sizeof(regnames)/sizeof(*regnames); ++i) {
        if (sv_cmp_cstr(tok, regnames[i]) == 0) {
            return i;
        }
    }
    panic("Bad register name: \"%.*s\"", tok.size, tok.data);
}

u32 asm_export_symbols(u32 address, const char *srcfile, String_View source_code, SymbolTable *table) {
    int lineno = 0;
    while (source_code.size > 0) {
        lineno++;

        String_View line = sv_split_char(&source_code, '\n');
        line = sv_split_char(&line, ';'); // Remove comments.
        sv_trim_left(&line);
        sv_trim_right(&line);
        if (line.size == 0) continue; // If the first non-space character is ';', the line is one big comment we shall ignore.

        String_View tok = asm_chop_token(&line);
        if (!tok.size) continue;
        AsmProp prop = (AsmProp) {
            .srcfile=srcfile,
            .lineno=lineno,
            .line=&line,
            .symbols=table,
            .address=address
        };
        if (tok.data[tok.size-1] == ':') {
            tok.size -= 1;
            SymbolType type = ASM_SYMBOL_LOCAL;
            if (tok.size && tok.data[tok.size-1] == ':') { // "::" at the end of a line means that the symbol is global.
                type = ASM_SYMBOL_GLOBAL;
                tok.size -= 1;
            }
            if (!tok.size) {
                panic("Attempted to create a symbol with no name", NULL);
            }
            Symbol sym = (Symbol) {
                .type = type,
                .label = tok,
                .address = address
            };
            da_append(table, sym);
            continue;
        }
        if (tok.data[0] == '.') {
            if (sv_cmp_cstr(tok, ".db") == 0) {
                address += 1;
            }
            else if (sv_cmp_cstr(tok, ".dp") == 0) {
            }
            else if (sv_cmp_cstr(tok, ".dw") == 0) {
                address += 2;
            }
            else if (sv_cmp_cstr(tok, ".dd") == 0) {
                address += 4;
            }
            else if (sv_cmp_cstr(tok, ".org") == 0) {
                u32 i = asm_parse_expr(prop);
                address = i;
            }
            else if (sv_cmp_cstr(tok, ".equ") == 0) {
                String_View tok = asm_chop_token(&line);
                if (!tok.size) {
                    panic("Attempted to create a symbol with no name", NULL);
                }

                u32 address = asm_parse_expr(prop);
                Symbol sym = (Symbol) {
                    .type = ASM_SYMBOL_LOCAL, // TODO: It would be nice if we could export constants, but I am too lazy to actually implement this.
                    .label = tok,
                    .address = address
                };
                da_append(table, sym);
            }
            else if (sv_cmp_cstr(tok, ".ld") == 0) {
                address += 8;
            }
            else if (sv_cmp_cstr(tok, ".if") == 0 ||
                     sv_cmp_cstr(tok, ".ifn") == 0) {
                address += 12;
            }
            else if (sv_cmp_cstr(tok, ".str") == 0) {
                for (size_t i = 1; i < line.size; ++i) {  // Skipping the whitespace
                    if (line.data[i] == '\\') {
                        ++i;
                        // Assume that the '\' symbol is followed by only one additional symbol.
                        address += 1;
                    }
                    else {
                        address += 1;
                    }
                }
            }
            else if (sv_cmp_cstr(tok, ".inc") == 0) {
                sv_trim_left(&line);
                char *filename = malloc(line.size + 1);
                if (!filename) {
                    fprintf(stderr, "\x1b[31mFailed to allocate a string: %s\x1b[0m\n", strerror(errno));
                    exit(1);
                }
                memcpy(filename, line.data, line.size);
                filename[line.size] = 0;

                size_t src_size; // Source code -> String View
                char *src = (char *)read_file(filename, &src_size);
                if (src == NULL) {
                    panic("Failed to read file '%s': %s", filename, strerror(errno));
                }
                String_View sv = (String_View) {
                    .data = src,
                    .size = src_size
                };
                free(filename);
                address = asm_export_symbols(address, filename, sv, table);
            }
            else if (sv_cmp_cstr(tok, ".incbin") == 0) {
                sv_trim_left(&line);
                char *filename = malloc(line.size + 1);
                if (!filename) {
                    fprintf(stderr, "\x1b[31mFailed to allocate a string: %s\x1b[0m\n", strerror(errno));
                    exit(1);
                }
                memcpy(filename, line.data, line.size);
                filename[line.size] = 0;
                size_t size = get_file_size(filename); // Hopefully nobody will modify the file before the assembling step.
                if (size == -1) {
                    panic("Failed to open the file: %s", strerror(errno));
                }
                free(filename);
                address += size;
            }
            else if (sv_cmp_cstr(tok, ".incsym") == 0) {
                sv_trim_left(&line);
                char *filename = malloc(line.size + 1);
                if (!filename) {
                    fprintf(stderr, "\x1b[31mFailed to allocate a string: %s\x1b[0m\n", strerror(errno));
                    exit(1);
                }
                memcpy(filename, line.data, line.size);
                filename[line.size] = 0;
                size_t size;
                u8 *data = read_file(filename, &size);
                if (!data) {
                    panic("Failed to open file: %s", strerror(errno));
                }
                int status = parse_symbols(table, filename, data, size);
                if (status != 0) {
                    panic("Failed to parse symbol table", 0);
                    exit(status);
                }
                if (size == -1) {
                    panic("Failed to open the file: %s", strerror(errno));
                }
                free(filename);
            }
            else {
                panic("Bad pseudo instruction name: %.*s", tok.size, tok.data);
            }
        }
        else {
            address += 4;
        }
    }
    return address;
}

void append_instruction(ByteArray *output, Instruction inst) {
    da_append(output, (inst.integer >> 0 ) & 0xFF);
    da_append(output, (inst.integer >> 8 ) & 0xFF);
    da_append(output, (inst.integer >> 16) & 0xFF);
    da_append(output, (inst.integer >> 24) & 0xFF);
}

u32 assemble(u32 address, const char *srcfile, String_View source_code, ByteArray *output, SymbolTable *table) {
    // for (int i = 0; i < table->count; ++i) {
    //     printf("%.*s\n", table->items[i].label.size, table->items[i].label.data);
    // }
    int lineno = 0;
    while (source_code.size > 0) {
        lineno++;

        String_View line = sv_split_char(&source_code, '\n');
        line = sv_split_char(&line, ';'); // Remove comments.
        sv_trim_left(&line);
        sv_trim_right(&line);
        if (line.size == 0) continue; // If the first non-space character is ';', the line is a one big comment we shall ignore.
        if (DEBUG)
            printf("Encountered line: \"%.*s\"\n", line.size, line.data);
        String_View tok = asm_chop_token(&line);
        if (!tok.size) continue;
        if (tok.data[tok.size-1] == ':') {
            continue;
        }
        AsmProp prop = (AsmProp) {
            .srcfile=srcfile,
            .lineno=lineno,
            .line=&line,
            .symbols=table,
            .address=address
        };
        if (tok.data[0] == '.') {
            if (sv_cmp_cstr(tok, ".db") == 0) {
                u32 imm = asm_parse_expr(prop);
                if (imm >= 1<<8) {
                    warning("Too large 8 bit constant: h%08X\n", imm);
                }
                da_append(output, imm&0xFF);
                address += 1;
            }
            else if (sv_cmp_cstr(tok, ".dp") == 0) {
                printf("%s,%d: %d\n", srcfile, lineno, asm_parse_expr(prop));
            }
            else if (sv_cmp_cstr(tok, ".equ") == 0) {
            }
            else if (sv_cmp_cstr(tok, ".dw") == 0) {
                u32 imm = asm_parse_expr(prop);
                if (imm >= 1<<16) {
                    warning("Too large 16 bit constant: h%08X\n", imm);
                }
                da_append(output, imm&0xFF);
                da_append(output, (imm>>8)&0xFF);
                address += 2;
            }
            else if (sv_cmp_cstr(tok, ".dd") == 0) {
                u32 imm = asm_parse_expr(prop);
                da_append(output, imm&0xFF);
                da_append(output, (imm>>8)&0xFF);
                da_append(output, (imm>>16)&0xFF);
                da_append(output, (imm>>24)&0xFF);
                address += 4;
            }
            else if (sv_cmp_cstr(tok, ".org") == 0) {
                u32 i = asm_parse_expr(prop);
                address = i;
            }
            else if (sv_cmp_cstr(tok, ".ld") == 0) {
                u32 imm = asm_parse_expr(prop);
                int a = asm_parse_reg(prop);
                if (a == 001) { // PC
                    warning("Writing to the PC register may lead to PC corruption, due to the nature of '.ld' pseudo instruction. It generates two separated instructions, ldh (i>>20)&0xFFF reg and ldl i&0xFFFFF reg, hopefully, you see why this may cause the corruption when the register is the PC", 0);
                }
                // Already 32bit :-)
                append_instruction(output, (Instruction) {
                    .p = {
                        .opcode = OP_LDH,
                        .ar = a,
                        .imm = (imm >> 20) & 0xFFF,
                    }
                });
                append_instruction(output, (Instruction) {
                    .p = {
                        .opcode = OP_LDL,
                        .ar = a,
                        .imm = imm & 0xFFFFF,
                    }
                });
                // da_append(output, OP_LDH);
                // da_append(output, (imm>>16)&0xFF);
                // da_append(output, (imm>>24)&0xFF);
                // da_append(output, a);
                // da_append(output, OP_LDL);
                // da_append(output, imm&0xFF);
                // da_append(output, (imm>>8)&0xFF);
                // da_append(output, a);
                address += 8;
            }
            // else if (sv_cmp_cstr(tok, ".if") == 0 ||
            //          sv_cmp_cstr(tok, ".ifn") == 0) {
            //     int negative = sv_cmp_cstr(tok, ".ifn") == 0;
            //     int rega = asm_parse_reg(prop);
            //     String_View cond = asm_chop_token(&line);
            //     int regb = asm_parse_reg(prop);
            //     int regx = asm_parse_reg(prop);
            //     int regy = asm_parse_reg(prop);
            //     da_append(output, OP_CMP);
            //     da_append(output, rega);
            //     da_append(output, regb);
            //     da_append(output, 27); // t0
            //     da_append(output, OP_TSBI);
            //     da_append(output, 27);
            //     if (sv_cmp_cstr(cond, "o*"))
            //         da_append(output, 10);
            //     else if (sv_cmp_cstr(cond, "c+"))
            //         da_append(output, 9);
            //     else if (sv_cmp_cstr(cond, "c-"))
            //         da_append(output, 8);
            //     else if (sv_cmp_cstr(cond, ">u"))
            //         da_append(output, 7);
            //     else if (sv_cmp_cstr(cond, "<u"))
            //         da_append(output, 6);
            //     else if (sv_cmp_cstr(cond, ">s"))
            //         da_append(output, 5);
            //     else if (sv_cmp_cstr(cond, "<s"))
            //         da_append(output, 4);
            //     else if (sv_cmp_cstr(cond, "!="))
            //         da_append(output, 3);
            //     else if (sv_cmp_cstr(cond, "=="))
            //         da_append(output, 2);
            //     else if (sv_cmp_cstr(cond, "="))
            //         da_append(output, 2);
            //     else
            //         panic("Invalid condition: \"%.*s\"", cond.size, cond.data);
            //     da_append(output, 27); // t0
            //     if (negative)
            //         da_append(output, OP_MVO);
            //     else
            //         da_append(output, OP_MVE);
            //     da_append(output, 27); // t0
            //     da_append(output, regx);
            //     da_append(output, regy); // t0
            //     address += 12;
            // }
            else if (sv_cmp_cstr(tok, ".str") == 0) {
                for (size_t i = 1; i < line.size; ++i) {  // Skipping the whitespace
                    if (line.data[i] == '\\') {
                        ++i;
                        switch (line.data[i]) {
                        case 'n':
                            da_append(output, '\n');
                        break;
                        case 'r':
                            da_append(output, '\r');
                        break;
                        case 't':
                            da_append(output, '\t');
                        break;
                        case '0':
                            da_append(output, '\0');
                        break;
                        case '\\':
                            da_append(output, '\\');
                        break;
                        default:
                            warning("Unexpected escape code '\\%c', ignoring", line.data[i]);
                        }
                        address += 1;
                    }
                    else {
                        da_append(output, line.data[i]);
                        address += 1;
                    }
                }
            }
            else if (sv_cmp_cstr(tok, ".inc") == 0) {
                sv_trim_left(&line);
                char *filename = malloc(line.size + 1);
                if (!filename) {
                    fprintf(stderr, "\x1b[31mFailed to allocate a string: %s\x1b[0m\n", strerror(errno));
                    exit(1);
                }
                memcpy(filename, line.data, line.size);
                filename[line.size] = 0;

                size_t src_size; // Source code -> String View
                char *src = (char *)read_file(filename, &src_size);
                if (src == NULL) {
                    panic("Failed to read file '%s': %s", filename, strerror(errno));
                }
                String_View sv = (String_View) {
                    .data = src,
                    .size = src_size
                };
                address = assemble(address, filename, sv, output, table);
                free(filename);
                free(src);
            }
            else if (sv_cmp_cstr(tok, ".incbin") == 0) {
                sv_trim_left(&line);
                char *filename = malloc(line.size + 1);
                if (!filename) {
                    fprintf(stderr, "\x1b[31mFailed to allocate %zu bytes: %s\x1b[0m\n", line.size + 1, strerror(errno));
                    exit(1);
                }
                memcpy(filename, line.data, line.size);
                filename[line.size] = 0;
                size_t size;
                u8 *data = read_file(filename, &size);
                if (!data) {
                    panic("Failed to open file: %s", strerror(errno));
                }
                free(filename);
                da_extend(output, size, data);
                address += size;
                free(data);
            }
            else if (sv_cmp_cstr(tok, ".incsym") == 0) {
            }
            else {
                panic("Bad pseudo instruction name: %.*s", tok.size, tok.data);
            }
        }
        else {
            AsmInst *inst = asm_get_inst(tok);
            if (!inst) {
                panic("Bad instruction name: %.*s", tok.size, tok.data);
            }

            // [opcode:7] [ar:5] [br:5] [cr:5] [spec:10] - R type
            // [opcode:7] [ar:5] [br:5] [imm:15]         - I type
            // [opcode:7] [ar:5] [imm:20]                - P type
            // [opcode:7] [imm:25]                       - S type

            OpCode op = inst->op;

            if (DEBUG)
                printf("Produced opcode %02X\n", op);

            Instruction geninst;
            geninst.r.opcode = op;
            if (inst->enc == INST_R) {
                geninst.r.ar = (inst->flags & INST_NOAR) == 0 ? asm_parse_reg(prop) : 0;
                geninst.r.br = (inst->flags & INST_NOBR) == 0 ? asm_parse_reg(prop) : 0;
                geninst.r.cr = (inst->flags & INST_NOCR) == 0 ? asm_parse_reg(prop) : 0;
                geninst.r.spec = 0;
            }
            else if (inst->enc == INST_I) {
                geninst.i.ar = (inst->flags & INST_NOAR) == 0 ? asm_parse_reg(prop) : 0;
                u32 imm = (inst->flags & INST_NOIMM) == 0 ? asm_parse_expr(prop) : 0;
                geninst.i.imm = imm;
                if (imm >= 1<<15) {
                    warning("Too large 15 bit constant: h%08X\n", imm);
                }
                geninst.i.br = (inst->flags & INST_NOBR) == 0 ? asm_parse_reg(prop) : 0;
            }
            else if (inst->enc == INST_P) {
                u32 imm = (inst->flags & INST_NOIMM) == 0 ? asm_parse_expr(prop) : 0;
                geninst.p.imm = imm;
                if (imm >= 1<<20) {
                    warning("Too large 20 bit constant: h%08X\n", imm);
                }
                geninst.p.ar = (inst->flags & INST_NOAR) == 0 ? asm_parse_reg(prop) : 0;
            }
            else if (inst->enc == INST_S) {
                u32 imm = (inst->flags & INST_NOIMM) == 0 ? asm_parse_expr(prop) : 0;
                geninst.s.imm = imm;
                if (imm >= 1<<25) {
                    warning("Too large 25 bit constant: h%08X\n", imm);
                }
            }
            append_instruction(output, geninst);
            address += 4;
        }
    }
    return address;
}

int unassemble(Byte_View bin, String_Builder *sb) {
    size_t pc = 0;
    while (pc < bin.size) {
        OpCode op = bin.data[pc] & 0x7F; // NOTE: depends on the structure Instruction
        AsmInst *geninst = asm_get_inst_by_op(op);

        // Stolen from src/cpu.c, author: me.
        u32 a = bin.data[pc];
        u32 b = bin.data[pc+1];
        u32 c = bin.data[pc+2];
        u32 d = bin.data[pc+3];
        u32 value = a | (b << 8) | (c << 16) | (d << 24);
        Instruction inst = *(Instruction *)&value;

        unsigned ar = bin.data[pc+1];
        unsigned br = bin.data[pc+2];
        unsigned imm = (br<<8)|ar;
        unsigned cr = bin.data[pc+3];
        // If the instruction seems to be invalid, treat it as dd.
        if (geninst == NULL) {
            sb_printf(sb, ".dd 0x%08X\n", value);
            pc += 4;
            continue;
        }
        size_t curr_sb_size = sb->count;
        sb_printf(sb, "%s", geninst->name);

        if (geninst->enc == INST_R) {
            if ((geninst->flags & INST_NOAR) == 0) sb_printf(sb, " x%u", inst.r.ar);
            if ((geninst->flags & INST_NOBR) == 0) sb_printf(sb, " x%u", inst.r.br);
            if ((geninst->flags & INST_NOCR) == 0) sb_printf(sb, " x%u", inst.r.cr);
        }
        else if (geninst->enc == INST_I) {
            if ((geninst->flags & INST_NOAR) == 0) sb_printf(sb, " x%u", inst.i.ar);
            if ((geninst->flags & INST_NOIMM) == 0) sb_printf(sb, " %u", inst.i.imm);
            if ((geninst->flags & INST_NOBR) == 0) sb_printf(sb, " x%u", inst.i.br);
        }
        else if (geninst->enc == INST_P) {
            if ((geninst->flags & INST_NOIMM) == 0) sb_printf(sb, " %u", inst.p.imm);
            if ((geninst->flags & INST_NOAR) == 0) sb_printf(sb, " x%u", inst.p.ar);
        }
        else if (geninst->enc == INST_S) {
            if ((geninst->flags & INST_NOIMM) == 0) sb_printf(sb, " %u", inst.s.imm);
        }

        sb_printf(sb, "%*s; h%02X h%02X h%02X h%02X at h%02X\n", 40-(sb->count-curr_sb_size), "", bin.data[pc], bin.data[pc+1], bin.data[pc+2], bin.data[pc+3], pc);
        pc += 4;
    }

    return 0;
}
