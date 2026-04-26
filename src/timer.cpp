#include "timer.hpp"

void timer_init(Timer *timer, InterruptController *interrupts)
{
    timer->interrupts = interrupts;
}

u8 timer_divider(const Timer &timer) {
    return timer.curDivider;
}
u8 timer_counter(const Timer &timer) {
    return timer.curCounter;
}
u8 timer_modulo(const Timer &timer) {
    return timer.curModulo;
}
u8 timer_control(const Timer &timer) {
    return timer.curControl;
}
void timer_set_counter(Timer *timer, u8 value) {
    timer->curCounter = value;
}
void timer_set_modulo(Timer *timer, u8 value) {
    timer->curModulo = value;
}
void timer_set_control(Timer *timer, u8 value) {
    timer->curControl = value;
}

void timer_tick(Timer *timer, int cycles)
{
    timer->divider_cycles_ += cycles;
    while (timer->divider_cycles_ >= 256) {
        timer->divider_cycles_ -= 256;
        ++timer->curDivider;
    }

    int threshold = 0;
    switch (timer->curControl & 0x03) {
        case 0:
            threshold = 1024;
            break;
        case 1:
            threshold = 16;
            break;
        case 2:
            threshold = 64;
            break;
        case 3:
            threshold = 256;
            break;
    }
    if (timer->curControl & 0x04) {
        timer->tima_cycles += cycles;
        while (timer->tima_cycles >= threshold) {
            timer->tima_cycles -= threshold;
            if (timer->curCounter == 0xFF) {
                timer->curCounter = timer->curModulo;
                interrupt_controller_request(timer->interrupts, InterruptType::Timer);
            } else {
                ++timer->curCounter;
            }
        }
    }
}

void timer_reset_divider(Timer *timer) {
    timer->curDivider = 0;
    timer->divider_cycles_ = 0;
}
