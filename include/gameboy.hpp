#pragma once

#include "cartridge.hpp"
#include "cpu.hpp"
#include "interrupt_controller.hpp"
#include "joypad.hpp"
#include "memory_bus.hpp"
#include "ppu.hpp"
#include "timer.hpp"

struct GameBoy {
    Cartridge curCartridge;
    InterruptController curInterrupts;
    Timer curTimer;
    Ppu curPpu;
    Joypad curJoypad;
    MemoryBus curBus;
    Cpu curCpu;
};

void gameboy_init(GameBoy *gameboy, Cartridge cartridge);
void gameboy_run_steps(GameBoy *gameboy, int instruction_count);
