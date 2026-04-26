#include "joypad.hpp"

u8 button_mask(JoypadButton button) {
    switch (button) {
    case JoypadButton::Right:
    case JoypadButton::A:
        return 1 << 0;
    case JoypadButton::Left:
    case JoypadButton::B:
        return 1 << 1;
    case JoypadButton::Up:
    case JoypadButton::Select:
        return 1 << 2;
    case JoypadButton::Down:
    case JoypadButton::Start:
        return 1 << 3;
    }

    return 0;
}

bool is_direction_button(JoypadButton button) {
    return button == JoypadButton::Right ||
           button == JoypadButton::Left ||
           button == JoypadButton::Up ||
           button == JoypadButton::Down;
}

void joypad_init(Joypad *joypad, InterruptController *interrupts) {
    joypad->interrupts = interrupts;
    joypad->curSelection = 0x30;
    joypad->actionButtons = 0x0F;
    joypad->directionButtons = 0x0F;
}

u8 joypad_read(const Joypad &joypad) {
    u8 button_bits = 0x0F;
    if ((joypad.curSelection & 0x10) == 0) {
        button_bits &= joypad.directionButtons;
    }
    if ((joypad.curSelection & 0x20) == 0) {
        button_bits &= joypad.actionButtons;
    }

    return (u8)(0xC0 | joypad.curSelection | button_bits);
}

void joypad_write(Joypad *joypad, u8 value) {
    joypad->curSelection = value & 0x30;
}

void joypad_set_button(Joypad *joypad, JoypadButton button, bool pressed) {
    u8 &group = is_direction_button(button) ? joypad->directionButtons : joypad->actionButtons;
    const u8 mask = button_mask(button);
    const bool was_released = (group & mask) != 0;

    if (pressed) {
        group &= (u8)~mask;
    }
    else {
        group |= mask;
    }

    if (pressed && was_released) {
        interrupt_controller_request(joypad->interrupts, InterruptType::Joypad);
    }
}
