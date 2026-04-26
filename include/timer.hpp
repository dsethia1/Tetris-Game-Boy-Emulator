#pragma once

#include "interrupt_controller.hpp"
#include "types.hpp"

struct Timer {
    InterruptController *interrupts = nullptr;
    int divider_cycles_ = 0;
    u8 curDivider = 0;
    u8 curCounter = 0;
    u8 curModulo = 0;
    u8 curControl = 0;
    int tima_cycles = 0;
};

void timer_init(Timer *timer, InterruptController *interrupts);
u8 timer_divider(const Timer &timer);
u8 timer_counter(const Timer &timer);
u8 timer_modulo(const Timer &timer);
u8 timer_control(const Timer &timer);
void timer_set_counter(Timer *timer, u8 value);
void timer_set_modulo(Timer *timer, u8 value);
void timer_set_control(Timer *timer, u8 value);
void timer_tick(Timer *timer, int cycles);
void timer_reset_divider(Timer *timer);
