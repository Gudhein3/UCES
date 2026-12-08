#include "cpu.h"
#include "libasm.h"

static int is_pc_rewritten = 0;

u32 read_register(u8 r) {
    if (r == 0) return 0;
    if (r == 1) return vm.pc;
    if (r >= 32) return 0;
    return vm.registers[r-2];
}

void write_register(u8 r, u32 d) {
    if (r == 0) return;
    if (r == 1) {
        vm.pc = d;
        is_pc_rewritten = 1;
        return;
    }
    if (r >= 32) return;
    vm.registers[r-2] = d;
}

void write_registerl(u8 r, u32 d) {
    if (r == 0) return;
    if (r == 1) {
        vm.pc = (vm.pc & ~NONES(20)) | (d & NONES(20));
        is_pc_rewritten = 1;
        return;
    }
    if (r >= 32) return;
    vm.registers[r-2] = (vm.registers[r-2] & ~NONES(20)) | (d & NONES(20));
}

void write_registerh(u8 r, u32 d) {
    if (r == 0) return;
    if (r == 1) {
        vm.pc = (vm.pc & ~(NONES(12) << 20)) | (d & NONES(12) << 20);
        is_pc_rewritten = 1;
        return;
    }
    if (r >= 32) return;
    vm.registers[r-2] = (vm.registers[r-2] & ~(NONES(12) << 20)) | ((d & NONES(12)) << 20);
}

#define RR read_register
#define WR write_register
#define WRl write_registerl
#define WRh write_registerh

void dump() {
    fprintf(stderr, "---- DUMP ----\n");
    fprintf(stderr, "Registers:\n");
    for (int i = 0; i < 32; ++i) {
        fprintf(stderr, "  x%-2d %-4s: 0x%08X\n", i, regnames[i], RR(i));
    }
    fprintf(stderr, "Special registers:\n");
    for (int i = 0; i < sizeof(vm.sreg.array)/sizeof(u32); ++i) {
        fprintf(stderr, "  %-2d: 0x%08X", i, vm.sreg.array[i]);
        if ((i + 1) % 8 == 0) putchar('\n');
    }
    fprintf(stderr, "\nVM state:\n");
    fprintf(stderr, "memory: %p\n", vm.memory);
    fprintf(stderr, "memory_size: 0x%08X\n", vm.memory_size);
}

u8 MR8(u32 addr) {
    addr -= vm.sreg.r.mm_start;
    return addr + 1 > vm.sreg.r.mm_size ? 0 : PEEK8(addr);
}
u16 MR16(u32 addr) {
    addr -= vm.sreg.r.mm_start;
    return addr + 2 > vm.sreg.r.mm_size ? 0 : PEEK16(addr);
}
u32 MR32(u32 addr) {
    addr -= vm.sreg.r.mm_start;
    return addr + 4 > vm.sreg.r.mm_size ? 0 : PEEK32(addr);
}
u32 MRS8(u32 addr) {
    addr -= vm.sreg.r.mm_start;
    return addr + 1 > vm.sreg.r.mm_size ? 0 : PEEKS8(addr);
}
u32 MRS16(u32 addr) {
    addr -= vm.sreg.r.mm_start;
    return addr + 2 > vm.sreg.r.mm_size ? 0 : PEEKS16(addr);
}
void MW8(u32 addr, u8 b) {
    addr -= vm.sreg.r.mm_start;
    if (addr + 2 > vm.sreg.r.mm_size) return;
    POKE8(addr, b);
}
void MW16(u32 addr, u16 b) {
    addr -= vm.sreg.r.mm_start;
    if (addr + 2 > vm.sreg.r.mm_size) return;
    POKE16(addr, b);
}
void MW32(u32 addr, u32 b) {
    addr -= vm.sreg.r.mm_start;
    if (addr + 2 > vm.sreg.r.mm_size) return;
    POKE32(addr, b);
}

Instruction fetch_instruction(u32 pc) {
    u32 a = MR8(pc);
    u32 b = MR8(pc+1);
    u32 c = MR8(pc+2);
    u32 d = MR8(pc+3);
    u32 value = a | (b << 8) | (c << 16) | (d << 24);
    return *(Instruction *)&value;
}

typedef EIS(*CpuInstImpl)(Instruction inst, u8 ar, u8 br, u8 cr, u32 a, u32 b, u32 c, u16 spec);

#define define_instruction(name) static EIS cpu_##name(Instruction inst, u8 ar, u8 br, u8 cr, u32 a, u32 b, u32 c, u16 spec) {

#include "insts.c.in"

static CpuInstImpl procedure_array[128] = {
    [OP_ADD]   = cpu_add,
    [OP_SUB]   = cpu_sub,
    [OP_AND]   = cpu_and,
    [OP_OR]    = cpu_or,
    [OP_XOR]   = cpu_xor,
    [OP_LDL]   = cpu_ldl,
    [OP_LDH]   = cpu_ldh,
    [OP_NEG]   = cpu_neg,
    [OP_NOT]   = cpu_not,
    [OP_DIV]   = cpu_div,
    [OP_IDIV]  = cpu_idiv,
    [OP_REM]   = cpu_rem,
    [OP_IREM]  = cpu_irem,
    [OP_MUL]   = cpu_mul,
    [OP_IMUL]  = cpu_imul,
    [OP_WR8]   = cpu_wr8,
    [OP_WR16]  = cpu_wr16,
    [OP_WR32]  = cpu_wr32,
    [OP_RD8]   = cpu_rd8,
    [OP_RD16]  = cpu_rd16,
    [OP_RD32]  = cpu_rd32,
    [OP_RDS8]  = cpu_rds8,
    [OP_RDS16] = cpu_rds16,
    [OP_CMP]   = cpu_cmp,
    [OP_MV]    = cpu_mv,
    [OP_MVE]   = cpu_mve,
    [OP_MVO]   = cpu_mvo,
    [OP_TSBI]  = cpu_tsbi,
    [OP_TSI]   = cpu_tsi,
    [OP_TSB]   = cpu_tsb,
    [OP_TS]    = cpu_ts,
    [OP_CALL]  = cpu_call,
    [OP_CALLI] = cpu_calli,
    [OP_JI]    = cpu_ji,
    [OP_LSL]   = cpu_lsl,
    [OP_LSR]   = cpu_lsr,
    [OP_LSLI]  = cpu_lsli,
    [OP_LSRI]  = cpu_lsri,
    [OP_ANDI]  = cpu_andi,
    [OP_ORI]   = cpu_ori,
    [OP_ADDI]  = cpu_addi,
    [OP_PREL]  = cpu_prel,
    [OP_LDLX]  = cpu_ldlx,
    [OP_LDHX]  = cpu_ldhx,
    [OP_WRR32] = cpu_wrr32,
    [OP_RDR32] = cpu_rdr32,
    [OP_HLT]   = cpu_hlt,
    [OP_ECALL] = cpu_ecall,
    [OP_SRLD]  = cpu_srld,
    [OP_SRWR]  = cpu_srwr,
    [OP_DEBUG] = cpu_debug,
    [OP_INT]   = cpu_int,
    [OP_IRET]  = cpu_iret,
};

int cpu_tick() {
    is_pc_rewritten = 0;
    Instruction inst = fetch_instruction(vm.pc);
    u8 op = inst.r.opcode;

    // printf("%d %d %d %d %d\n", inst.r.opcode, inst.r.ar, inst.r.br, inst.r.cr, inst.r.spec);
    // printf("%d %d %d\n", RR(inst.r.ar), RR(inst.r.br), RR(inst.r.cr));

    u32 orig_pc = vm.pc;
    CpuInstImpl procedure = procedure_array[op & 127];
    if (procedure) {
        EIS res = procedure(inst, inst.r.ar, inst.r.br, inst.r.cr, RR(inst.r.ar), RR(inst.r.br), RR(inst.r.cr), inst.r.spec);
            // exit(1);
        if (res != 0) return res;
    }
    else {
        fault("Illegal instruction: 0x%08X(le; opcode %d) at 0x%08X", inst.integer, op, vm.pc);
    }
    if (is_pc_rewritten == 1) {
        if (DBG >= 2)
            fprintf(stderr, "[DEBUG] Jump %08X -> %08X\n", orig_pc, RR(001));
        return EIS_OVPC;
    }
    return 0;
}
