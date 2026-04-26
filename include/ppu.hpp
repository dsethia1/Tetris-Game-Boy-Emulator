#pragma once

#include "interrupt_controller.hpp"
#include "types.hpp"

#include <array>

struct Ppu {
    InterruptController *interrupts = nullptr;
    std::array<u8, 0x2000> curVram{};
    std::array<u8, 0xA0> curOam{};

    u8 lcdc = 0x91;
    u8 scy = 0x00;
    u8 scx = 0x00;
    u8 ly = 0x00;
    u8 bgp = 0xFC;
    u8 obp0 = 0xFF;
    u8 obp1 = 0xFF;
    u8 wy = 0x00;
    u8 wx = 0x00;
    std::array<u8, 160 * 144> framebuffer{};
    std::array<u8, 160 * 144> bgColorIndices{};
    int dots = 0;
};

void ppu_init(Ppu *ppu, InterruptController *interrupts);
u8 ppu_read_vram(const Ppu &ppu, u16 offset);
void ppu_write_vram(Ppu *ppu, u16 offset, u8 value);
u8 ppu_read_oam(const Ppu &ppu, u16 offset);
void ppu_write_oam(Ppu *ppu, u16 offset, u8 value);
void ppu_tick(Ppu *ppu, int cycles);
const std::array<u8, 160 * 144> &ppu_get_framebuffer(const Ppu &ppu);
