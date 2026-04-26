#pragma once

#include "types.hpp"

enum class InterruptType : u8 {
    VBlank = 1 << 0,
    LcdStat = 1 << 1,
    Timer = 1 << 2,
    Serial = 1 << 3,
    Joypad = 1 << 4,
};

struct InterruptController {
    u8 interrupt_enable = 0;
    u8 interrupt_flags = 0;
    bool master_enable = false;
};

void interrupt_controller_request(InterruptController *interrupts, InterruptType interrupt);
