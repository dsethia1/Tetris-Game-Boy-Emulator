#pragma once

#include "cartridge.hpp"
#include "interrupt_controller.hpp"
#include "joypad.hpp"
#include "ppu.hpp"
#include "timer.hpp"
#include "types.hpp"

#include <array>
#include <functional>

struct MemoryBus {
    Cartridge *cartridge = nullptr;
    InterruptController *interrupts = nullptr;
    Timer *timer = nullptr;
    Ppu *ppu = nullptr;
    Joypad *joypad = nullptr;
    std::function<void(char)> serial_output;
    std::array<u8, 0x2000> external_ram_{};
    std::array<u8, 0x2000> work_ram_{};
    std::array<u8, 0x7F> high_ram_{};
    std::array<u8, 0x80> curIo{};
};

void memory_bus_init(
    MemoryBus *bus,
    Cartridge *cartridge,
    InterruptController *interrupts,
    Timer *timer,
    Ppu *ppu,
    Joypad *joypad);
u8 memory_bus_read_byte(const MemoryBus &bus, u16 address);
void memory_bus_write_byte(MemoryBus *bus, u16 address, u8 value);
u16 memory_bus_read_word(const MemoryBus &bus, u16 address);
void memory_bus_write_word(MemoryBus *bus, u16 address, u16 value);
