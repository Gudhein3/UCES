#ifndef _CPU_INCLUDE
#define _CPU_INCLUDE
#include "uces.h"
#include "mmu.h"

typedef enum {
    EIS_HALT = 1<<0,
    EIS_OVPC = 1<<1,
} EIS;

#define INTERRUPTIONS_CAPACITY 16

typedef struct {
    u32 user : 1;
    u32 interruptions : 1;
    u32 dummy : 30;
} CPUFlags;

typedef struct {
    u8 *memory;
    u32 memory_size;
    u32 registers[30];
    u32 pc;
    union {
        u32 array[8 + INTERRUPTIONS_CAPACITY * 4];
        struct {
            // mm - Mapped Memory
            u32 scratch, mm_start, mm_size;
            CPUFlags flags;
            u32 saved_pc, saved_mm_start, saved_mm_size, saved_flags;
            // pc:       int * 4 + 0
            // mm_start: int * 4 + 1
            // mm_size:  int * 4 + 2
            // flags:    int * 4 + 3
            u32 interruptions[INTERRUPTIONS_CAPACITY * 4];
        } r;
    } sreg; // Special REGisters
} VM;
extern VM vm;

void dump();
#define fault(fmt, ...) do {dump(); fprintf(stderr, "fault " __FILE__ "," __STR(__LINE__) ": " fmt"\n", __VA_ARGS__); abort();} while(0)
#define panic(fmt, ...) do {fprintf(stderr, "panic " __FILE__ "," __STR(__LINE__) ": " fmt"\n", __VA_ARGS__); abort();} while(0)

typedef enum {
    OP_ADD   = 0x00,
    OP_SUB   = 0x01,
    OP_AND   = 0x02,
    OP_OR    = 0x03,
    OP_XOR   = 0x04,
    OP_LDL   = 0x05,
    OP_LDH   = 0x06,

    OP_NEG   = 0x07,
    OP_NOT   = 0x08,
    OP_DIV   = 0x09,
    OP_IDIV  = 0x0A,
    OP_REM   = 0x0B,
    OP_IREM  = 0x0C,
    OP_MUL   = 0x0D,
    OP_IMUL  = 0x0E,

    OP_WR8   = 0x0F,
    OP_WR16  = 0x10,
    OP_WR32  = 0x11,

    OP_RD8   = 0x12,
    OP_RD16  = 0x13,
    OP_RD32  = 0x14,

    OP_RDS8  = 0x15,
    OP_RDS16 = 0x16,

    OP_CMP   = 0x17,

    OP_MV    = 0x18,
    OP_MVE   = 0x19,
    OP_MVO   = 0x1A,
    OP_TSBI  = 0x1B,
    OP_TSI   = 0x1C,
    OP_TSB   = 0x1D,
    OP_TS    = 0x1E,
    OP_CALL  = 0x1F,
    OP_CALLI = 0x20,
    OP_JI    = 0x21,

    OP_LSL   = 0x22,
    OP_LSR   = 0x23,
    OP_LSLI  = 0x24,
    OP_LSRI  = 0x25,
    OP_ANDI  = 0x26,
    OP_ORI   = 0x27,
    OP_ADDI  = 0x28,
    OP_PREL  = 0x29,

    OP_LDLX  = 0x2A,
    OP_LDHX  = 0x2B,
    OP_WRR32 = 0x2C,
    OP_RDR32 = 0x2D,

    OP_HLT   = 0x70,
    OP_ECALL = 0x71,
    OP_SRLD  = 0x72,
    OP_SRWR  = 0x73,
    OP_DEBUG = 0x74,
    OP_INT   = 0x75,
    OP_IRET  = 0x76,
} OpCode;

// Shall be 4 bytes wide
typedef union {
    struct {
        u32 opcode : 7;
        u32 ar : 5;
        u32 br : 5;
        u32 cr : 5;
        u32 spec : 10;
    } r;
    struct {
        u32 opcode : 7;
        u32 ar : 5;
        u32 br : 5;
        u32 imm : 15;
    } i;
    struct {
        u32 opcode : 7;
        u32 ar : 5;
        u32 imm : 20;
    } p;
    struct {
        u32 opcode : 7;
        u32 imm : 25;
    } s;
    u32 integer;
} Instruction;

u32 read_register(u8 r);
void write_register(u8 r, u32 d);
void write_registerl(u8 r, u32 d);
void write_registerh(u8 r, u32 d);

Instruction fetch_instruction(u32 pc);
int cpu_tick();


#endif // _CPU_INCLUDE
