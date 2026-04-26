#pragma once

#include "types.hpp"

struct Registers {
    u8 a = 0;
    u8 f = 0;
    u8 b = 0;
    u8 c = 0;
    u8 d = 0;
    u8 e = 0;
    u8 h = 0;
    u8 l = 0;
    u16 sp = 0;
    u16 pc = 0;
};

Registers registers_post_boot_defaults();
u16 registers_af(const Registers &registers);
void registers_set_af(Registers *registers, u16 value);
u16 registers_bc(const Registers &registers);
void registers_set_bc(Registers *registers, u16 value);
u16 registers_de(const Registers &registers);
void registers_set_de(Registers *registers, u16 value);
u16 registers_hl(const Registers &registers);
void registers_set_hl(Registers *registers, u16 value);
bool registers_zero(const Registers &registers);
void registers_set_zero(Registers *registers, bool value);
bool registers_subtract(const Registers &registers);
void registers_set_subtract(Registers *registers, bool value);
bool registers_half_carry(const Registers &registers);
void registers_set_half_carry(Registers *registers, bool value);
bool registers_carry(const Registers &registers);
void registers_set_carry(Registers *registers, bool value);
