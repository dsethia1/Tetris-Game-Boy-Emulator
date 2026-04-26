#include "interrupt_controller.hpp"

void interrupt_controller_request(InterruptController *interrupts, InterruptType interrupt) {
    interrupts->interrupt_flags |= (u8)interrupt;
}
