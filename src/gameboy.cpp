#include "gameboy.hpp"

#include <utility>

void gameboy_init(GameBoy *gameboy, Cartridge cartridge) {
    gameboy->curCartridge = std::move(cartridge);
    timer_init(&gameboy->curTimer, &gameboy->curInterrupts);
    ppu_init(&gameboy->curPpu, &gameboy->curInterrupts);
    joypad_init(&gameboy->curJoypad, &gameboy->curInterrupts);
    memory_bus_init(
        &gameboy->curBus,
        &gameboy->curCartridge,
        &gameboy->curInterrupts,
        &gameboy->curTimer,
        &gameboy->curPpu,
        &gameboy->curJoypad);
    cpu_init(&gameboy->curCpu, &gameboy->curBus, &gameboy->curInterrupts);
}

void gameboy_run_steps(GameBoy *gameboy, int instruction_count) {
    for (int i = 0; i < instruction_count; ++i) {
        const int cycles = cpu_step(&gameboy->curCpu);
        timer_tick(&gameboy->curTimer, cycles);
        ppu_tick(&gameboy->curPpu, cycles);
    }
}
