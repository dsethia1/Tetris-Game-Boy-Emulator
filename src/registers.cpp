#include "registers.hpp"

constexpr u8 ZERO_FLAG = 0b1000'0000;
constexpr u8 SUBTRACT_FLAG = 0b0100'0000;
constexpr u8 HALF_CARRY_FLAG = 0b0010'0000;
constexpr u8 CARRY_FLAG = 0b0001'0000;

u16 combine(u8 high, u8 low) {
    return (u16)((high << 8) | low);
}

u8 high_byte(u16 value) {
    return (u8)(value >> 8);
}

u8 low_byte(u16 value) {
    return (u8)(value & 0xFF);
}

bool flag_is_set(const Registers &registers, u8 flag) {
    return (registers.f & flag) != 0;
}

void set_flag(Registers *registers, u8 flag, bool value) {
    if (value) {
        registers->f |= flag;
    } else {
        registers->f &= (u8)(~flag);
    }

    registers->f &= 0xF0;
}

Registers registers_post_boot_defaults() {
    Registers registers;
    registers_set_af(&registers, 0x01B0);
    registers_set_bc(&registers, 0x0013);
    registers_set_de(&registers, 0x00D8);
    registers_set_hl(&registers, 0x014D);
    registers.sp = 0xFFFE;
    registers.pc = 0x0100;
    return registers;
}

u16 registers_af(const Registers &registers) {
    return combine(registers.a, registers.f);
}
void registers_set_af(Registers *registers, u16 value) {
    registers->a = high_byte(value);
    registers->f = low_byte(value) & 0xF0;
}
u16 registers_bc(const Registers &registers) {
    return combine(registers.b, registers.c);
}
void registers_set_bc(Registers *registers, u16 value) {
    registers->b = high_byte(value);
    registers->c = low_byte(value);
}
u16 registers_de(const Registers &registers) {
    return combine(registers.d, registers.e);
}
void registers_set_de(Registers *registers, u16 value) {
    registers->d = high_byte(value);
    registers->e = low_byte(value);
}
u16 registers_hl(const Registers &registers) {
    return combine(registers.h, registers.l);
}
void registers_set_hl(Registers *registers, u16 value) {
    registers->h = high_byte(value);
    registers->l = low_byte(value);
}
bool registers_zero(const Registers &registers) {
    return flag_is_set(registers, ZERO_FLAG);
}
void registers_set_zero(Registers *registers, bool value) {
    set_flag(registers, ZERO_FLAG, value);
}
bool registers_subtract(const Registers &registers) {
    return flag_is_set(registers, SUBTRACT_FLAG);
}
void registers_set_subtract(Registers *registers, bool value) {
    set_flag(registers, SUBTRACT_FLAG, value);
}
bool registers_half_carry(const Registers &registers) {
    return flag_is_set(registers, HALF_CARRY_FLAG);
}
void registers_set_half_carry(Registers *registers, bool value) {
    set_flag(registers, HALF_CARRY_FLAG, value);
}
bool registers_carry(const Registers &registers) {
    return flag_is_set(registers, CARRY_FLAG);
}
void registers_set_carry(Registers *registers, bool value) {
    set_flag(registers, CARRY_FLAG, value);
}
