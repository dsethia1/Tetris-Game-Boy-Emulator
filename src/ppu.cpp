#include "ppu.hpp"

void ppu_init(Ppu *ppu, InterruptController *interrupts) {
    ppu->interrupts = interrupts;
}

u8 ppu_read_vram(const Ppu &ppu, u16 offset) {
    return ppu.curVram.at(offset);
}
void ppu_write_vram(Ppu *ppu, u16 offset, u8 value) {
    ppu->curVram.at(offset) = value;
}
u8 ppu_read_oam(const Ppu &ppu, u16 offset) {
    return ppu.curOam.at(offset);
}
void ppu_write_oam(Ppu *ppu, u16 offset, u8 value) {
    ppu->curOam.at(offset) = value;
}

u8 palette_shade(u8 palette, u8 color_index) {
    return (palette >> (color_index * 2)) & 0x3;
}

u8 tile_pixel_color(const Ppu &ppu, u8 tile_index, int row_in_tile, int x_in_tile) {
    const bool signed_addressing = !(ppu.lcdc & (1 << 4));
    u16 tile_addr;
    if (signed_addressing) {
        tile_addr = (u16)(0x1000 + (static_cast<int8_t>(tile_index) * 16));
    } else {
        tile_addr = (u16)(tile_index * 16);
    }

    const u8 lo = ppu.curVram.at(tile_addr + row_in_tile * 2);
    const u8 hi = ppu.curVram.at(tile_addr + row_in_tile * 2 + 1);
    const int bit = 7 - x_in_tile;
    return (u8)((((hi >> bit) & 1) << 1) | ((lo >> bit) & 1));
}

void render_background_scanline(Ppu *ppu) {
    const u16 map_base = (ppu->lcdc & (1 << 3)) ? 0x1C00 : 0x1800;

    for (int x = 0; x < 160; ++x) {
        const int bg_x = (ppu->scx + x) % 256;
        const int bg_y = (ppu->scy + ppu->ly) % 256;

        const u16 map_addr = map_base + (bg_y / 8) * 32 + (bg_x / 8);
        const u8 tile_index = ppu->curVram.at(map_addr);

        const u8 color = tile_pixel_color(*ppu, tile_index, bg_y % 8, bg_x % 8);
        const size_t framebuffer_index = (size_t)(ppu->ly * 160 + x);
        ppu->bgColorIndices[framebuffer_index] = color;
        ppu->framebuffer[framebuffer_index] = palette_shade(ppu->bgp, color);
    }
}

void clear_background_scanline(Ppu *ppu) {
    for (int x = 0; x < 160; ++x) {
        const size_t framebuffer_index = (size_t)(ppu->ly * 160 + x);
        ppu->bgColorIndices[framebuffer_index] = 0;
        ppu->framebuffer[framebuffer_index] = palette_shade(ppu->bgp, 0);
    }
}

void render_window_scanline(Ppu *ppu) {
    if ((ppu->lcdc & (1 << 5)) == 0 || ppu->ly < ppu->wy) {
        return;
    }

    const int window_x = ppu->wx - 7;
    if (window_x >= 160) {
        return;
    }

    const u16 map_base = (ppu->lcdc & (1 << 6)) ? 0x1C00 : 0x1800;
    const int window_y = ppu->ly - ppu->wy;
    for (int x = 0; x < 160; ++x) {
        const int window_pixel_x = x - window_x;
        if (window_pixel_x < 0 || window_pixel_x >= 256) {
            continue;
        }

        const u16 map_addr = map_base + (window_y / 8) * 32 + (window_pixel_x / 8);
        const u8 tile_index = ppu->curVram.at(map_addr);
        const u8 color = tile_pixel_color(*ppu, tile_index, window_y % 8, window_pixel_x % 8);
        const size_t framebuffer_index = (size_t)(ppu->ly * 160 + x);
        ppu->bgColorIndices[framebuffer_index] = color;
        ppu->framebuffer[framebuffer_index] = palette_shade(ppu->bgp, color);
    }
}

void render_sprite_scanline(Ppu *ppu) {
    if ((ppu->lcdc & (1 << 1)) == 0) {
        return;
    }

    const int sprite_height = (ppu->lcdc & (1 << 2)) ? 16 : 8;
    int rendered_sprites = 0;
    for (int sprite = 0; sprite < 40 && rendered_sprites < 10; ++sprite) {
        const int oam_offset = sprite * 4;
        const int sprite_y = ppu->curOam.at(oam_offset) - 16;
        const int sprite_x = ppu->curOam.at(oam_offset + 1) - 8;
        u8 tile_index = ppu->curOam.at(oam_offset + 2);
        const u8 attributes = ppu->curOam.at(oam_offset + 3);

        if (ppu->ly < sprite_y || ppu->ly >= sprite_y + sprite_height) {
            continue;
        }

        ++rendered_sprites;
        int row = ppu->ly - sprite_y;
        if ((attributes & (1 << 6)) != 0) {
            row = sprite_height - 1 - row;
        }
        if (sprite_height == 16) {
            tile_index &= 0xFE;
        }

        const u16 tile_addr = (u16)(tile_index * 16 + row * 2);
        const u8 lo = ppu->curVram.at(tile_addr);
        const u8 hi = ppu->curVram.at(tile_addr + 1);
        const bool x_flip = (attributes & (1 << 5)) != 0;
        const bool behind_bg = (attributes & (1 << 7)) != 0;
        const u8 palette = (attributes & (1 << 4)) ? ppu->obp1 : ppu->obp0;

        for (int pixel = 0; pixel < 8; ++pixel) {
            const int screen_x = sprite_x + pixel;
            if (screen_x < 0 || screen_x >= 160) {
                continue;
            }

            const int tile_pixel = x_flip ? pixel : 7 - pixel;
            const u8 color = (u8)((((hi >> tile_pixel) & 1) << 1) | ((lo >> tile_pixel) & 1));
            if (color == 0) {
                continue;
            }

            const size_t framebuffer_index = (size_t)(ppu->ly * 160 + screen_x);
            if (behind_bg && ppu->bgColorIndices[framebuffer_index] != 0) {
                continue;
            }

            ppu->framebuffer[framebuffer_index] = palette_shade(palette, color);
        }
    }
}

void render_scanline(Ppu *ppu) {
    if ((ppu->lcdc & 1) != 0) {
        render_background_scanline(ppu);
    } else {
        clear_background_scanline(ppu);
    }
    render_window_scanline(ppu);
    render_sprite_scanline(ppu);
}

void ppu_tick(Ppu *ppu, int cycles) {
    ppu->dots += cycles * 4;
    if (ppu->dots >= 456) {
        ppu->dots -= 456;
        if (ppu->ly < 144) {
            render_scanline(ppu);
        }
        ppu->ly = (ppu->ly + 1) % 154;

        if (ppu->ly == 144) {
            interrupt_controller_request(ppu->interrupts, InterruptType::VBlank);
        }
    }
}

const std::array<u8, 160 * 144> &ppu_get_framebuffer(const Ppu &ppu) {
    return ppu.framebuffer;
}
