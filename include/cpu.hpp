#pragma once

#include "interrupt_controller.hpp"
#include "memory_bus.hpp"
#include "registers.hpp"
#include "types.hpp"

struct Cpu {
    MemoryBus* bus = nullptr;
    InterruptController* interrupts = nullptr;
    Registers curRegisters;
    bool curHalted = false;
    int ime_pending = 0;
};

void cpu_init(Cpu* cpu, MemoryBus* bus, InterruptController* interrupts);
Registers* cpu_registers(Cpu* cpu);
const Registers* cpu_registers_const(const Cpu& cpu);
bool cpu_halted(const Cpu& cpu);
int cpu_step(Cpu* cpu);
