#include "cpu.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

u8 cpu_read_next_byte(Cpu *cpu) {
    const u8 value = memory_bus_read_byte(*cpu->bus, cpu->curRegisters.pc);
    ++cpu->curRegisters.pc;
    return value;
}

u16 cpu_read_next_2bytes(Cpu *cpu) {
    u8 lo = cpu_read_next_byte(cpu);
    u8 hi = cpu_read_next_byte(cpu);
    return (u16)((hi << 8) | lo);
}

void cpu_push_word(Cpu *cpu, u16 value) {
    cpu->curRegisters.sp -= 2;
    memory_bus_write_word(cpu->bus, cpu->curRegisters.sp, value);
}

u16 cpu_pop_word(Cpu *cpu) {
    u16 value = memory_bus_read_word(*cpu->bus, cpu->curRegisters.sp);
    cpu->curRegisters.sp += 2;
    return value;
}

int cpu_halt_internal(Cpu *cpu) {
    cpu->curHalted = true;
    return 4;
}

[[noreturn]] void cpu_invalid_opcode(Cpu *cpu, u8 opcode) {
    ostringstream message;
    message << "invalid Game Boy opcode 0x" << hex << setw(2) << setfill('0')
            << (int)opcode << " executed at PC=0x"
            << setw(4) << (int)(cpu->curRegisters.pc - 1);
    throw runtime_error(message.str());
}

int cpu_service_interrupt(Cpu *cpu, u8 interrupt_bit, u16 jump) {
    cpu->interrupts->master_enable = false;
    cpu->interrupts->interrupt_flags &= (u8)(~interrupt_bit);
    cpu_push_word(cpu, cpu->curRegisters.pc);
    cpu->curRegisters.pc = jump;
    return 20;
}

int cpu_interrupt(Cpu *cpu) {
    u8 interrupt_pending =
        cpu->interrupts->interrupt_enable & cpu->interrupts->interrupt_flags;

    if (interrupt_pending == 0) {
        return -1;
    }

    if (cpu->curHalted) {
        cpu->curHalted = false;
    }

    if (!cpu->interrupts->master_enable) {
        return -1;
    }

    if (interrupt_pending & 0x01) {
        return cpu_service_interrupt(cpu, 0x01, 0x40);
    }
    if (interrupt_pending & 0x02) {
        return cpu_service_interrupt(cpu, 0x02, 0x48);
    }
    if (interrupt_pending & 0x04) {
        return cpu_service_interrupt(cpu, 0x04, 0x50);
    }
    if (interrupt_pending & 0x08) {
        return cpu_service_interrupt(cpu, 0x08, 0x58);
    }
    return cpu_service_interrupt(cpu, 0x10, 0x60);
}

u8 reg_get(Cpu *cpu, u8 code) {
    switch (code) {
        case 0:
            return cpu->curRegisters.b;
        case 1:
            return cpu->curRegisters.c;
        case 2:
            return cpu->curRegisters.d;
        case 3:
            return cpu->curRegisters.e;
        case 4:
            return cpu->curRegisters.h;
        case 5:
            return cpu->curRegisters.l;
        case 6:
            return memory_bus_read_byte(*cpu->bus, registers_hl(cpu->curRegisters));
        default:
            return cpu->curRegisters.a;
    }
}

void reg_set(Cpu *cpu, u8 code, u8 value) {
    switch (code) {
        case 0:
            cpu->curRegisters.b = value;
            break;
        case 1:
            cpu->curRegisters.c = value;
            break;
        case 2:
            cpu->curRegisters.d = value;
            break;
        case 3:
            cpu->curRegisters.e = value;
            break;
        case 4:
            cpu->curRegisters.h = value;
            break;
        case 5:
            cpu->curRegisters.l = value;
            break;
        case 6:
            memory_bus_write_byte(cpu->bus, registers_hl(cpu->curRegisters), value);
            break;
        default:
            cpu->curRegisters.a = value;
            break;
    }
}

void alu_add(Cpu *cpu, u8 val, bool with_carry) {
    u8 c = (with_carry && registers_carry(cpu->curRegisters)) ? 1 : 0;
    u16 result = cpu->curRegisters.a + val + c;
    registers_set_subtract(&cpu->curRegisters, false);
    registers_set_half_carry(&cpu->curRegisters, (cpu->curRegisters.a & 0xF) + (val & 0xF) + c > 0xF);
    registers_set_carry(&cpu->curRegisters, result > 0xFF);
    cpu->curRegisters.a = (u8)result;
    registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == 0);
}

void alu_sub(Cpu *cpu, u8 val, bool with_carry) {
    u8 c = (with_carry && registers_carry(cpu->curRegisters)) ? 1 : 0;
    u8 result = cpu->curRegisters.a - val - c;
    registers_set_subtract(&cpu->curRegisters, true);
    registers_set_half_carry(&cpu->curRegisters, (cpu->curRegisters.a & 0xF) < (val & 0xF) + c);
    registers_set_carry(&cpu->curRegisters, cpu->curRegisters.a < (u16)val + c);
    cpu->curRegisters.a = result;
    registers_set_zero(&cpu->curRegisters, result == 0);
}

void alu_and(Cpu *cpu, u8 val) {
    cpu->curRegisters.a &= val;
    registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == 0);
    registers_set_subtract(&cpu->curRegisters, false);
    registers_set_half_carry(&cpu->curRegisters, true);
    registers_set_carry(&cpu->curRegisters, false);
}

void alu_xor(Cpu *cpu, u8 val) {
    cpu->curRegisters.a ^= val;
    registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == 0);
    registers_set_subtract(&cpu->curRegisters, false);
    registers_set_half_carry(&cpu->curRegisters, false);
    registers_set_carry(&cpu->curRegisters, false);
}

void alu_or(Cpu *cpu, u8 val) {
    cpu->curRegisters.a |= val;
    registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == 0);
    registers_set_subtract(&cpu->curRegisters, false);
    registers_set_half_carry(&cpu->curRegisters, false);
    registers_set_carry(&cpu->curRegisters, false);
}

void alu_cp(Cpu *cpu, u8 val) {
    registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == val);
    registers_set_subtract(&cpu->curRegisters, true);
    registers_set_half_carry(&cpu->curRegisters, (cpu->curRegisters.a & 0xF) < (val & 0xF));
    registers_set_carry(&cpu->curRegisters, cpu->curRegisters.a < val);
}

void alu_add_hl(Cpu *cpu, u16 val) {
    u16 hl = registers_hl(cpu->curRegisters);
    u32 result = hl + val;
    registers_set_subtract(&cpu->curRegisters, false);
    registers_set_half_carry(&cpu->curRegisters, (hl & 0xFFF) + (val & 0xFFF) > 0xFFF);
    registers_set_carry(&cpu->curRegisters, result > 0xFFFF);
    registers_set_hl(&cpu->curRegisters, (u16)result);
}

int cpu_execute_cb(Cpu *cpu) {
    u8 cb_op = cpu_read_next_byte(cpu);
    u8 reg = cb_op & 0x7;
    u8 val = reg_get(cpu, reg);
    bool mem = (reg == 6);

    if (cb_op >= 0xC0) {
        u8 bit = (cb_op >> 3) & 0x7;
        reg_set(cpu, reg, val | (u8)(1 << bit));
        return mem ? 16 : 8;
    }

    if (cb_op >= 0x80) {
        u8 bit = (cb_op >> 3) & 0x7;
        reg_set(cpu, reg, val & (u8) ~(1 << bit));
        return mem ? 16 : 8;
    }

    if (cb_op >= 0x40) {
        u8 bit = (cb_op >> 3) & 0x7;
        registers_set_zero(&cpu->curRegisters, !(val & (1 << bit)));
        registers_set_subtract(&cpu->curRegisters, false);
        registers_set_half_carry(&cpu->curRegisters, true);
        return mem ? 12 : 8;
    }

    u8 op = (cb_op >> 3) & 0x7;
    u8 result;

    switch (op) {
        case 0: { // rlc
            u8 top = (val >> 7) & 1;
            result = (u8)((val << 1) | top);
            registers_set_carry(&cpu->curRegisters, top);
            break;
        }
        case 1: { // rrc
            u8 bot = val & 1;
            result = (u8)((val >> 1) | (bot << 7));
            registers_set_carry(&cpu->curRegisters, bot);
            break;
        }
        case 2: { // rl
            u8 old_carry = registers_carry(cpu->curRegisters) ? 1 : 0;
            registers_set_carry(&cpu->curRegisters, (val >> 7) & 1);
            result = (u8)((val << 1) | old_carry);
            break;
        }
        case 3: { // rr
            u8 old_carry = registers_carry(cpu->curRegisters) ? 1 : 0;
            registers_set_carry(&cpu->curRegisters, val & 1);
            result = (u8)((val >> 1) | (old_carry << 7));
            break;
        }
        case 4: { // sla
            registers_set_carry(&cpu->curRegisters, (val >> 7) & 1);
            result = (u8)(val << 1);
            break;
        }
        case 5: { // sra
            registers_set_carry(&cpu->curRegisters, val & 1);
            result = (u8)((val >> 1) | (val & 0x80));
            break;
        }
        case 6: { // swap
            result = (u8)((val << 4) | (val >> 4));
            registers_set_carry(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_zero(&cpu->curRegisters, result == 0);
            reg_set(cpu, reg, result);
            return mem ? 16 : 8;
        }
        default: { // srl
            registers_set_carry(&cpu->curRegisters, val & 1);
            result = (u8)(val >> 1);
            break;
        }
    }

    registers_set_zero(&cpu->curRegisters, result == 0);
    registers_set_subtract(&cpu->curRegisters, false);
    registers_set_half_carry(&cpu->curRegisters, false);
    reg_set(cpu, reg, result);
    return mem ? 16 : 8;
}

void cpu_init(Cpu *cpu, MemoryBus *bus, InterruptController *interrupts) {
    cpu->bus = bus;
    cpu->interrupts = interrupts;
    cpu->curRegisters = registers_post_boot_defaults();
    cpu->curHalted = false;
    cpu->ime_pending = 0;
}

Registers *cpu_registers(Cpu *cpu) {
    return &cpu->curRegisters;
}

const Registers *cpu_registers_const(const Cpu &cpu) {
    return &cpu.curRegisters;
}

bool cpu_halted(const Cpu &cpu) {
    return cpu.curHalted;
}

int cpu_step(Cpu *cpu) {
    if (cpu->ime_pending == 2) {
        cpu->interrupts->master_enable = true;
        cpu->ime_pending = 0;
    }

    int valid_interrupt = cpu_interrupt(cpu);
    if (valid_interrupt != -1) {
        return valid_interrupt;
    }

    if (cpu->curHalted) {
        return 4;
    }

    u8 opcode = cpu_read_next_byte(cpu);
    int cycles = 0;
    bool executed_ei = false;

    if (opcode >= 0x40 && opcode <= 0x7F && opcode != 0x76) {
        // ld r,r
        u8 dst = (opcode >> 3) & 0x7;
        u8 src = opcode & 0x7;
        reg_set(cpu, dst, reg_get(cpu, src));
        cycles = (dst == 6 || src == 6) ? 8 : 4;
    }
    else if (opcode >= 0x80 && opcode <= 0xBF) {
        // alu A,r
        u8 op = (opcode >> 3) & 0x7;
        u8 src = opcode & 0x7;
        u8 val = reg_get(cpu, src);
        bool mem = (src == 6);
        switch (op) {
            case 0:
                alu_add(cpu, val, false);
                break;
            case 1: 
                alu_add(cpu, val, true);
                break;
            case 2:
                alu_sub(cpu, val, false);
                break;
            case 3:
                alu_sub(cpu, val, true);
                break;
            case 4: 
                alu_and(cpu, val);
                break;
            case 5:
                alu_xor(cpu, val);
                break;
            case 6:
                alu_or(cpu, val);
                break;
            case 7:
                alu_cp(cpu, val);
                break;
        }
        cycles = mem ? 8 : 4;
    }
    else
        switch (opcode) {

        case 0x00:
            cycles = 4;
            break;
        case 0x10:
            cpu_read_next_byte(cpu);
            cycles = cpu_halt_internal(cpu);
            break;
        case 0x76:
            cycles = cpu_halt_internal(cpu);
            break;
        case 0xF3:
            cpu->interrupts->master_enable = false;
            cpu->ime_pending = 0;
            cycles = 4;
            break;
        case 0xFB:
            cpu->ime_pending = 1;
            executed_ei = true;
            cycles = 4;
            break;
        case 0xD3:
        case 0xDB:
        case 0xDD:
        case 0xE3:
        case 0xE4:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xF4:
        case 0xFC:
        case 0xFD:
            cpu_invalid_opcode(cpu, opcode);
        case 0xCB:
            cycles = cpu_execute_cb(cpu);
            break;

        // 8 & 16 bit lds
        case 0x06:
            cpu->curRegisters.b = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x0E:
            cpu->curRegisters.c = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x16:
            cpu->curRegisters.d = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x1E:
            cpu->curRegisters.e = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x26:
            cpu->curRegisters.h = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x2E:
            cpu->curRegisters.l = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x3E:
            cpu->curRegisters.a = cpu_read_next_byte(cpu);
            cycles = 8;
            break;
        case 0x36:
            memory_bus_write_byte(cpu->bus, registers_hl(cpu->curRegisters), cpu_read_next_byte(cpu));
            cycles = 12;
            break;
        case 0x01:
            registers_set_bc(&cpu->curRegisters, cpu_read_next_2bytes(cpu));
            cycles = 12;
            break;
        case 0x11:
            registers_set_de(&cpu->curRegisters, cpu_read_next_2bytes(cpu));
            cycles = 12;
            break;
        case 0x21:
            registers_set_hl(&cpu->curRegisters, cpu_read_next_2bytes(cpu));
            cycles = 12;
            break;
        case 0x31:
            cpu->curRegisters.sp = cpu_read_next_2bytes(cpu);
            cycles = 12;
            break;
        case 0x08: {
            u16 addr = cpu_read_next_2bytes(cpu);
            memory_bus_write_word(cpu->bus, addr, cpu->curRegisters.sp);
            cycles = 20;
            break;
        }
        case 0xF9:
            cpu->curRegisters.sp = registers_hl(cpu->curRegisters);
            cycles = 8;
            break;
        case 0xF8: {
            i8 offset = (i8)cpu_read_next_byte(cpu);
            u16 sp = cpu->curRegisters.sp;
            registers_set_zero(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (sp & 0xF) + ((u8)offset & 0xF) > 0xF);
            registers_set_carry(&cpu->curRegisters, (sp & 0xFF) + (u8)offset > 0xFF);
            registers_set_hl(&cpu->curRegisters, (u16)(sp + offset));
            cycles = 12;
            break;
        }

        // mem lds
        case 0x02:
            memory_bus_write_byte(cpu->bus, registers_bc(cpu->curRegisters), cpu->curRegisters.a);
            cycles = 8;
            break;
        case 0x12:
            memory_bus_write_byte(cpu->bus, registers_de(cpu->curRegisters), cpu->curRegisters.a);
            cycles = 8;
            break;
        case 0x77:
            memory_bus_write_byte(cpu->bus, registers_hl(cpu->curRegisters), cpu->curRegisters.a);
            cycles = 8;
            break;
        case 0x0A:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, registers_bc(cpu->curRegisters));
            cycles = 8;
            break;
        case 0x1A:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, registers_de(cpu->curRegisters));
            cycles = 8;
            break;
        case 0x7E:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, registers_hl(cpu->curRegisters));
            cycles = 8;
            break;
        case 0x22:
            memory_bus_write_byte(cpu->bus, registers_hl(cpu->curRegisters), cpu->curRegisters.a);
            registers_set_hl(&cpu->curRegisters, registers_hl(cpu->curRegisters) + 1);
            cycles = 8;
            break;
        case 0x32:
            memory_bus_write_byte(cpu->bus, registers_hl(cpu->curRegisters), cpu->curRegisters.a);
            registers_set_hl(&cpu->curRegisters, registers_hl(cpu->curRegisters) - 1);
            cycles = 8;
            break;
        case 0x2A:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, registers_hl(cpu->curRegisters));
            registers_set_hl(&cpu->curRegisters, registers_hl(cpu->curRegisters) + 1);
            cycles = 8;
            break;
        case 0x3A:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, registers_hl(cpu->curRegisters));
            registers_set_hl(&cpu->curRegisters, registers_hl(cpu->curRegisters) - 1);
            cycles = 8;
            break;
        case 0xEA:
            memory_bus_write_byte(cpu->bus, cpu_read_next_2bytes(cpu), cpu->curRegisters.a);
            cycles = 16;
            break;
        case 0xFA:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, cpu_read_next_2bytes(cpu));
            cycles = 16;
            break;
        case 0xE0:
            memory_bus_write_byte(cpu->bus, (u16)(0xFF00 + cpu_read_next_byte(cpu)), cpu->curRegisters.a);
            cycles = 12;
            break;
        case 0xF0:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, (u16)(0xFF00 + cpu_read_next_byte(cpu)));
            cycles = 12;
            break;
        case 0xE2:
            memory_bus_write_byte(cpu->bus, (u16)(0xFF00 + cpu->curRegisters.c), cpu->curRegisters.a);
            cycles = 8;
            break;
        case 0xF2:
            cpu->curRegisters.a = memory_bus_read_byte(*cpu->bus, (u16)(0xFF00 + cpu->curRegisters.c));
            cycles = 8;
            break;

        // 8 bit inc/dec
        case 0x04: {
            u8 r = cpu->curRegisters.b;
            cpu->curRegisters.b = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.b == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x0C: {
            u8 r = cpu->curRegisters.c;
            cpu->curRegisters.c = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.c == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x14: {
            u8 r = cpu->curRegisters.d;
            cpu->curRegisters.d = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.d == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x1C: {
            u8 r = cpu->curRegisters.e;
            cpu->curRegisters.e = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.e == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x24: {
            u8 r = cpu->curRegisters.h;
            cpu->curRegisters.h = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.h == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x2C: {
            u8 r = cpu->curRegisters.l;
            cpu->curRegisters.l = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.l == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x3C: {
            u8 r = cpu->curRegisters.a;
            cpu->curRegisters.a = r + 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 4;
            break;
        }
        case 0x34: {
            u16 addr = registers_hl(cpu->curRegisters);
            u8 r = memory_bus_read_byte(*cpu->bus, addr);
            u8 res = r + 1;
            memory_bus_write_byte(cpu->bus, addr, res);
            registers_set_zero(&cpu->curRegisters, res == 0);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0xF);
            cycles = 12;
            break;
        }
        case 0x05: {
            u8 r = cpu->curRegisters.b;
            cpu->curRegisters.b = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.b == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x0D: {
            u8 r = cpu->curRegisters.c;
            cpu->curRegisters.c = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.c == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x15: {
            u8 r = cpu->curRegisters.d;
            cpu->curRegisters.d = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.d == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x1D: {
            u8 r = cpu->curRegisters.e;
            cpu->curRegisters.e = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.e == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x25: {
            u8 r = cpu->curRegisters.h;
            cpu->curRegisters.h = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.h == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x2D: {
            u8 r = cpu->curRegisters.l;
            cpu->curRegisters.l = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.l == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x3D: {
            u8 r = cpu->curRegisters.a;
            cpu->curRegisters.a = r - 1;
            registers_set_zero(&cpu->curRegisters, cpu->curRegisters.a == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 4;
            break;
        }
        case 0x35: {
            u16 addr = registers_hl(cpu->curRegisters);
            u8 r = memory_bus_read_byte(*cpu->bus, addr);
            u8 res = r - 1;
            memory_bus_write_byte(cpu->bus, addr, res);
            registers_set_zero(&cpu->curRegisters, res == 0);
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, (r & 0xF) == 0x0);
            cycles = 12;
            break;
        }

        // 16 bit inc/dec
        case 0x03:
            registers_set_bc(&cpu->curRegisters, registers_bc(cpu->curRegisters) + 1);
            cycles = 8;
            break;
        case 0x13:
            registers_set_de(&cpu->curRegisters, registers_de(cpu->curRegisters) + 1);
            cycles = 8;
            break;
        case 0x23:
            registers_set_hl(&cpu->curRegisters, registers_hl(cpu->curRegisters) + 1);
            cycles = 8;
            break;
        case 0x33:
            cpu->curRegisters.sp++;
            cycles = 8;
            break;
        case 0x0B:
            registers_set_bc(&cpu->curRegisters, registers_bc(cpu->curRegisters) - 1);
            cycles = 8;
            break;
        case 0x1B:
            registers_set_de(&cpu->curRegisters, registers_de(cpu->curRegisters) - 1);
            cycles = 8;
            break;
        case 0x2B:
            registers_set_hl(&cpu->curRegisters, registers_hl(cpu->curRegisters) - 1);
            cycles = 8;
            break;
        case 0x3B:
            cpu->curRegisters.sp--;
            cycles = 8;
            break;

        // add hl, rr
        case 0x09:
            alu_add_hl(cpu, registers_bc(cpu->curRegisters));
            cycles = 8;
            break;
        case 0x19:
            alu_add_hl(cpu, registers_de(cpu->curRegisters));
            cycles = 8;
            break;
        case 0x29:
            alu_add_hl(cpu, registers_hl(cpu->curRegisters));
            cycles = 8;
            break;
        case 0x39:
            alu_add_hl(cpu, cpu->curRegisters.sp);
            cycles = 8;
            break;

        case 0xE8: {
            i8 offset = (i8)cpu_read_next_byte(cpu);
            u16 sp = cpu->curRegisters.sp;
            registers_set_zero(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, (sp & 0xF) + ((u8)offset & 0xF) > 0xF);
            registers_set_carry(&cpu->curRegisters, (sp & 0xFF) + (u8)offset > 0xFF);
            cpu->curRegisters.sp = (u16)(sp + offset);
            cycles = 16;
            break;
        }

        // alu imm
        case 0xC6:
            alu_add(cpu, cpu_read_next_byte(cpu), false);
            cycles = 8;
            break;
        case 0xCE:
            alu_add(cpu, cpu_read_next_byte(cpu), true);
            cycles = 8;
            break;
        case 0xD6:
            alu_sub(cpu, cpu_read_next_byte(cpu), false);
            cycles = 8;
            break;
        case 0xDE:
            alu_sub(cpu, cpu_read_next_byte(cpu), true);
            cycles = 8;
            break;
        case 0xE6:
            alu_and(cpu, cpu_read_next_byte(cpu));
            cycles = 8;
            break;
        case 0xEE:
            alu_xor(cpu, cpu_read_next_byte(cpu));
            cycles = 8;
            break;
        case 0xF6:
            alu_or(cpu, cpu_read_next_byte(cpu));
            cycles = 8;
            break;
        case 0xFE:
            alu_cp(cpu, cpu_read_next_byte(cpu));
            cycles = 8;
            break;

        case 0x07: { // rlca
            u8 top = cpu->curRegisters.a >> 7;
            cpu->curRegisters.a = (u8)((cpu->curRegisters.a << 1) | top);
            registers_set_zero(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_carry(&cpu->curRegisters, top);
            cycles = 4;
            break;
        }
        case 0x0F: { // rrca
            u8 bot = cpu->curRegisters.a & 1;
            cpu->curRegisters.a = (u8)((cpu->curRegisters.a >> 1) | (bot << 7));
            registers_set_zero(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_carry(&cpu->curRegisters, bot);
            cycles = 4;
            break;
        }
        case 0x17: { // rla
            u8 old_carry = registers_carry(cpu->curRegisters) ? 1 : 0;
            u8 new_carry = cpu->curRegisters.a >> 7;
            cpu->curRegisters.a = (u8)((cpu->curRegisters.a << 1) | old_carry);
            registers_set_zero(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_carry(&cpu->curRegisters, new_carry);
            cycles = 4;
            break;
        }
        case 0x1F: { // rra
            u8 old_carry = registers_carry(cpu->curRegisters) ? 1 : 0;
            u8 new_carry = cpu->curRegisters.a & 1;
            cpu->curRegisters.a = (u8)((cpu->curRegisters.a >> 1) | (old_carry << 7));
            registers_set_zero(&cpu->curRegisters, false);
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_carry(&cpu->curRegisters, new_carry);
            cycles = 4;
            break;
        }

        // daa, cpl, scf, ccf
        case 0x27: {
            u8 a = cpu->curRegisters.a;
            bool n = registers_subtract(cpu->curRegisters);
            bool h = registers_half_carry(cpu->curRegisters);
            bool c = registers_carry(cpu->curRegisters);
            if (!n) {
                if (c || a > 0x99) {
                    a += 0x60;
                    registers_set_carry(&cpu->curRegisters, true);
                }
                if (h || (a & 0xF) > 9) {
                    a += 0x06;
                }
            } else {
                if (c) {
                    a -= 0x60;
                }
                if (h) {
                    a -= 0x06;
                }
            }
            cpu->curRegisters.a = a;
            registers_set_zero(&cpu->curRegisters, a == 0);
            registers_set_half_carry(&cpu->curRegisters, false);
            cycles = 4;
            break;
        }
        case 0x2F:
            cpu->curRegisters.a = ~cpu->curRegisters.a;
            registers_set_subtract(&cpu->curRegisters, true);
            registers_set_half_carry(&cpu->curRegisters, true);
            cycles = 4;
            break;
        case 0x37:
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_carry(&cpu->curRegisters, true);
            cycles = 4;
            break;
        case 0x3F:
            registers_set_subtract(&cpu->curRegisters, false);
            registers_set_half_carry(&cpu->curRegisters, false);
            registers_set_carry(&cpu->curRegisters, !registers_carry(cpu->curRegisters));
            cycles = 4;
            break;

        // jumps
        case 0xC3:
            cpu->curRegisters.pc = cpu_read_next_2bytes(cpu);
            cycles = 16;
            break;
        case 0xE9:
            cpu->curRegisters.pc = registers_hl(cpu->curRegisters);
            cycles = 4;
            break;
        case 0x18:
            cpu->curRegisters.pc += (i8)cpu_read_next_byte(cpu);
            cycles = 12;
            break;
        case 0x20: {
            i8 v = (i8)cpu_read_next_byte(cpu);
            if (!registers_zero(cpu->curRegisters)) {
                cpu->curRegisters.pc += v;
                cycles = 12;
            } else {
                cycles = 8;
            }
            break;
        }
        case 0x28: {
            i8 v = (i8)cpu_read_next_byte(cpu);
            if (registers_zero(cpu->curRegisters)) {
                cpu->curRegisters.pc += v;
                cycles = 12;
            } else {
                cycles = 8;
            }
            break;
        }
        case 0x30: {
            i8 v = (i8)cpu_read_next_byte(cpu);
            if (!registers_carry(cpu->curRegisters)) {
                cpu->curRegisters.pc += v;
                cycles = 12;
            } else {
                cycles = 8;
            }
            break;
        }
        case 0x38: {
            i8 v = (i8)cpu_read_next_byte(cpu);
            if (registers_carry(cpu->curRegisters)) {
                cpu->curRegisters.pc += v;
                cycles = 12;
            } else {
                cycles = 8;
            }
            break;
        }
        case 0xC2: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (!registers_zero(cpu->curRegisters)) {
                cpu->curRegisters.pc = addr;
                cycles = 16;
            } else {
                cycles = 12;
            }
            break;
        }
        case 0xCA: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (registers_zero(cpu->curRegisters)) {
                cpu->curRegisters.pc = addr;
                cycles = 16;
            } else {
                cycles = 12;
            }
            break;
        }
        case 0xD2: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (!registers_carry(cpu->curRegisters)) {
                cpu->curRegisters.pc = addr;
                cycles = 16;
            } else {
                cycles = 12;
            }
            break;
        }
        case 0xDA: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (registers_carry(cpu->curRegisters)) {
                cpu->curRegisters.pc = addr;
                cycles = 16;
            } else {
                cycles = 12;
            }
            break;
        }

        // call
        case 0xCD: {
            u16 addr = cpu_read_next_2bytes(cpu);
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = addr;
            cycles = 24;
            break;
        }
        case 0xC4: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (!registers_zero(cpu->curRegisters)) {
                cpu_push_word(cpu, cpu->curRegisters.pc);
                cpu->curRegisters.pc = addr;
                cycles = 24;
            } else {
                cycles = 12;
            }
            break;
        }
        case 0xCC: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (registers_zero(cpu->curRegisters)) {
                cpu_push_word(cpu, cpu->curRegisters.pc);
                cpu->curRegisters.pc = addr;
                cycles = 24;
            } else {
                cycles = 12;
            }
            break;
        }
        case 0xD4: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (!registers_carry(cpu->curRegisters)) {
                cpu_push_word(cpu, cpu->curRegisters.pc);
                cpu->curRegisters.pc = addr;
                cycles = 24;
            } else {
                cycles = 12;
            }
            break;
        }
        case 0xDC: {
            u16 addr = cpu_read_next_2bytes(cpu);
            if (registers_carry(cpu->curRegisters)) {
                cpu_push_word(cpu, cpu->curRegisters.pc);
                cpu->curRegisters.pc = addr;
                cycles = 24;
            } else {
                cycles = 12;
            }
            break;
        }

        // ret
        case 0xC9:
            cpu->curRegisters.pc = cpu_pop_word(cpu);
            cycles = 16;
            break;
        case 0xD9:
            cpu->curRegisters.pc = cpu_pop_word(cpu);
            cpu->interrupts->master_enable = true;
            cycles = 16;
            break;
        case 0xC0:
            if (!registers_zero(cpu->curRegisters)) {
                cpu->curRegisters.pc = cpu_pop_word(cpu);
                cycles = 20;
            } else {
                cycles = 8;
            }
            break;
        case 0xC8:
            if (registers_zero(cpu->curRegisters)) {
                cpu->curRegisters.pc = cpu_pop_word(cpu);
                cycles = 20;
            } else {
                cycles = 8;
            }
            break;
        case 0xD0:
            if (!registers_carry(cpu->curRegisters)) {
                cpu->curRegisters.pc = cpu_pop_word(cpu);
                cycles = 20;
            } else {
                cycles = 8;
            }
            break;
        case 0xD8:
            if (registers_carry(cpu->curRegisters)) {
                cpu->curRegisters.pc = cpu_pop_word(cpu);
                cycles = 20;
            } else {
                cycles = 8;
            }
            break;

        // rst
        case 0xC7:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x00;
            cycles = 16;
            break;
        case 0xCF:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x08;
            cycles = 16;
            break;
        case 0xD7:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x10;
            cycles = 16;
            break;
        case 0xDF:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x18;
            cycles = 16;
            break;
        case 0xE7:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x20;
            cycles = 16;
            break;
        case 0xEF:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x28;
            cycles = 16;
            break;
        case 0xF7:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x30;
            cycles = 16;
            break;
        case 0xFF:
            cpu_push_word(cpu, cpu->curRegisters.pc);
            cpu->curRegisters.pc = 0x38;
            cycles = 16;
            break;

        // push/pop
        case 0xC5:
            cpu_push_word(cpu, registers_bc(cpu->curRegisters));
            cycles = 16;
            break;
        case 0xD5:
            cpu_push_word(cpu, registers_de(cpu->curRegisters));
            cycles = 16;
            break;
        case 0xE5:
            cpu_push_word(cpu, registers_hl(cpu->curRegisters));
            cycles = 16;
            break;
        case 0xF5:
            cpu_push_word(cpu, registers_af(cpu->curRegisters));
            cycles = 16;
            break;
        case 0xC1:
            registers_set_bc(&cpu->curRegisters, cpu_pop_word(cpu));
            cycles = 12;
            break;
        case 0xD1:
            registers_set_de(&cpu->curRegisters, cpu_pop_word(cpu));
            cycles = 12;
            break;
        case 0xE1:
            registers_set_hl(&cpu->curRegisters, cpu_pop_word(cpu));
            cycles = 12;
            break;
        case 0xF1:
            registers_set_af(&cpu->curRegisters, cpu_pop_word(cpu));
            cycles = 12;
            break;

        default: {
            ostringstream message;
            message << "opcode 0x" << hex << setw(2) << setfill('0')
                    << (int)opcode << " is not implemented at PC=0x"
                    << setw(4) << (int)(cpu->curRegisters.pc - 1);
            throw runtime_error(message.str());
        }
    }

    if (!executed_ei && cpu->ime_pending == 1) {
        cpu->ime_pending = 2;
    }

    return cycles;
}
