#pragma once

#include "interrupt_controller.hpp"
#include "types.hpp"

struct Joypad {
    InterruptController *interrupts = nullptr;
    u8 curSelection = 0x30;
    u8 actionButtons = 0x0F;
    u8 directionButtons = 0x0F;
};

enum class JoypadButton {
    Right,
    Left,
    Up,
    Down,
    A,
    B,
    Select,
    Start,
};

void joypad_init(Joypad *joypad, InterruptController *interrupts);
u8 joypad_read(const Joypad &joypad);
void joypad_write(Joypad *joypad, u8 value);
void joypad_set_button(Joypad *joypad, JoypadButton button, bool pressed);
