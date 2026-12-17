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
        if ((i + 1) % 8 == 0) putc('\n', stderr);
    }
    fprintf(stderr, "\nVM state:\n");
    fprintf(stderr, "memory: %p\n", vm.memory);
    fprintf(stderr, "memory_size: 0x%08X\n", vm.memory_size);
}

u8 MR8(u32 addr) {
    return addr + 1 > vm.sreg.r.mm_size ? 0 : PEEK8(addr + vm.sreg.r.mm_start);
}
u16 MR16(u32 addr) {
    return addr + 2 > vm.sreg.r.mm_size ? 0 : PEEK16(addr + vm.sreg.r.mm_start);
}
u32 MR32(u32 addr) {
    return addr + 4 > vm.sreg.r.mm_size ? 0 : PEEK32(addr + vm.sreg.r.mm_start);
}
u32 MRS8(u32 addr) {
    return addr + 1 > vm.sreg.r.mm_size ? 0 : PEEKS8(addr + vm.sreg.r.mm_start);
}
u32 MRS16(u32 addr) {
    return addr + 2 > vm.sreg.r.mm_size ? 0 : PEEKS16(addr + vm.sreg.r.mm_start);
}
void MW8(u32 addr, u8 b) {
    if (addr + 2 > vm.sreg.r.mm_size) return;
    addr += vm.sreg.r.mm_start;
    POKE8(addr, b);
}
void MW16(u32 addr, u16 b) {
    if (addr + 2 > vm.sreg.r.mm_size) return;
    addr += vm.sreg.r.mm_start;
    POKE16(addr, b);
}
void MW32(u32 addr, u32 b) {
    if (addr + 2 > vm.sreg.r.mm_size) return;
    addr += vm.sreg.r.mm_start;
    POKE32(addr, b);
}

Instruction fetch_instruction(u32 pc) {
    // u32 a = MR8(pc);
    // u32 b = MR8(pc+1);
    // u32 c = MR8(pc+2);
    // u32 d = MR8(pc+3);
    // u32 value = a | (b << 8) | (c << 16) | (d << 24);
    return *(Instruction *)&vm.memory[pc];
}

typedef EIS(*CpuInstImpl)(Instruction inst, u8 ar, u8 br, u8 cr, u32 a, u32 b, u32 c, u16 spec);

#define define_instruction(name) static EIS _inst_##name(Instruction inst, u8 ar, u8 br, u8 cr, u32 a, u32 b, u32 c, u16 spec) {

#include "insts.c.in"

static CpuInstImpl procedure_array[128] = {
    [OP_ADD]   = _inst_add,
    [OP_SUB]   = _inst_sub,
    [OP_AND]   = _inst_and,
    [OP_OR]    = _inst_or,
    [OP_XOR]   = _inst_xor,
    [OP_LDL]   = _inst_ldl,
    [OP_LDH]   = _inst_ldh,
    [OP_NEG]   = _inst_neg,
    [OP_NOT]   = _inst_not,
    [OP_DIV]   = _inst_div,
    [OP_IDIV]  = _inst_idiv,
    [OP_REM]   = _inst_rem,
    [OP_IREM]  = _inst_irem,
    [OP_MUL]   = _inst_mul,
    [OP_IMUL]  = _inst_imul,
    [OP_WR8]   = _inst_wr8,
    [OP_WR16]  = _inst_wr16,
    [OP_WR32]  = _inst_wr32,
    [OP_RD8]   = _inst_rd8,
    [OP_RD16]  = _inst_rd16,
    [OP_RD32]  = _inst_rd32,
    [OP_RDS8]  = _inst_rds8,
    [OP_RDS16] = _inst_rds16,
    [OP_CMP]   = _inst_cmp,
    [OP_MV]    = _inst_mv,
    [OP_MVE]   = _inst_mve,
    [OP_MVO]   = _inst_mvo,
    [OP_TSBI]  = _inst_tsbi,
    [OP_TSI]   = _inst_tsi,
    [OP_TSB]   = _inst_tsb,
    [OP_TS]    = _inst_ts,
    [OP_CALL]  = _inst_call,
    [OP_CALLI] = _inst_calli,
    [OP_JI]    = _inst_ji,
    [OP_LSL]   = _inst_lsl,
    [OP_LSR]   = _inst_lsr,
    [OP_LSLI]  = _inst_lsli,
    [OP_LSRI]  = _inst_lsri,
    [OP_ANDI]  = _inst_andi,
    [OP_ORI]   = _inst_ori,
    [OP_ADDI]  = _inst_addi,
    [OP_PREL]  = _inst_prel,
    [OP_LDLX]  = _inst_ldlx,
    [OP_LDHX]  = _inst_ldhx,
    [OP_WRR32] = _inst_wrr32,
    [OP_RDR32] = _inst_rdr32,
    [OP_HLT]   = _inst_hlt,
    [OP_ECALL] = _inst_ecall,
    [OP_SRLD]  = _inst_srld,
    [OP_SRWR]  = _inst_srwr,
    [OP_DEBUG] = _inst_debug,
    [OP_INT]   = _inst_int,
    [OP_IRET]  = _inst_iret,
};

int cpu_int(int intno) {
    if (intno < INTERRUPTIONS_CAPACITY) {
        vm.sreg.r.saved_pc = RR(1) + 4;
        vm.sreg.r.saved_mm_start = vm.sreg.r.mm_start;
        vm.sreg.r.saved_mm_size  = vm.sreg.r.mm_size;
        vm.sreg.r.saved_flags    = vm.sreg.array[3];
        vm.sreg.r.mm_start       = vm.sreg.r.interruptions[1 + intno * 4];
        vm.sreg.r.mm_size        = vm.sreg.r.interruptions[2 + intno * 4];
        vm.sreg.array[3]         = vm.sreg.r.interruptions[3 + intno * 4];
        WR(1, vm.sreg.r.interruptions[0 + intno * 4]);
        return 1;
    }
    return 0;
}

int cpu_tick() {
    if (PROF == 1) {
        Prof_Begin(tick);
    }
    int res = 0;
    is_pc_rewritten = 0;
    if (vm.pc + vm.sreg.r.mm_start + 4 > MEMSIZE) {
        res = EIS_BOND;
        goto end;
    }
    Instruction inst = fetch_instruction(vm.pc + vm.sreg.r.mm_start);
    u8 op = inst.r.opcode;

    // printf("%d %d %d %d %d\n", inst.r.opcode, inst.r.ar, inst.r.br, inst.r.cr, inst.r.spec);
    // printf("%d %d %d\n", RR(inst.r.ar), RR(inst.r.br), RR(inst.r.cr));

    u32 orig_pc = vm.pc;
    CpuInstImpl procedure = procedure_array[op & 127];
    if (procedure) {
        res = procedure(inst, inst.r.ar, inst.r.br, inst.r.cr, RR(inst.r.ar), RR(inst.r.br), RR(inst.r.cr), inst.r.spec);
            // exit(1);
        if (res != 0) goto end;
    }
    else {
        fault("Illegal instruction: 0x%08X(le; opcode %d) at 0x%08X", inst.integer, op, vm.pc);
    }
    if (is_pc_rewritten == 1) {
        if (DBG >= 2)
            fprintf(stderr, "[DEBUG] Jump %08X -> %08X\n", orig_pc, RR(001));
        res = EIS_OVPC;
        goto end;
    }
    end:
    if (PROF == 1)
        Prof_End;
    return res;
}

static String_Builder inst_deasm = {0};

int cpu_run(int count) {
    for (int i = 0; i < count; ++i) {
        if (DBG >= 3) {
            inst_deasm.count = 0;
            unassemble((Byte_View) {vm.memory + vm.pc + vm.sreg.r.mm_start, 4}, &inst_deasm);
            fprintf(stderr, "[DEBUG] Inst: 0x%08X: %.*s", vm.pc, inst_deasm.count, inst_deasm.items);
        }
        int status = cpu_tick();
        if (DBG >= 4) {
            fprintf(stderr, "[DEBUG] Status: %d\n", status);
            dump();
        }
        if (DBG >= 5) {
            fprintf(stderr, "[DEBUG] Press Enter to continue\n");
            getchar();
        }
        if (status & EIS_HALT) return 1;
        if ((status & EIS_OVPC) == 0) vm.pc += 4;
        if (status & EIS_BOND) {
            cpu_int(EXPT_BOUND);
        }
    }
    return 0;
}
