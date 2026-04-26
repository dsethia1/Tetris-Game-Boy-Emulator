#include "memory_bus.hpp"

u8 read_rom(const MemoryBus &bus, u16 address) {
    if (address >= bus.cartridge->rom.size()) {
        return 0xFF;
    }

    return bus.cartridge->rom[address];
}

u8 read_io(const MemoryBus &bus, u16 address) {
    switch (address) {
        case 0xFF00:
            return joypad_read(*bus.joypad);
        case 0xFF40:
            return bus.ppu->lcdc;
        case 0xFF42:
            return bus.ppu->scy;
        case 0xFF43:
            return bus.ppu->scx;
        case 0xFF44:
            return bus.ppu->ly;
        case 0xFF47:
            return bus.ppu->bgp;
        case 0xFF48:
            return bus.ppu->obp0;
        case 0xFF49:
            return bus.ppu->obp1;
        case 0xFF4A:
            return bus.ppu->wy;
        case 0xFF4B:
            return bus.ppu->wx;
        case 0xFF04:
            return timer_divider(*bus.timer);
        case 0xFF05:
            return timer_counter(*bus.timer);
        case 0xFF06:
            return timer_modulo(*bus.timer);
        case 0xFF07:
            return timer_control(*bus.timer);
        case 0xFF0F:
            return bus.interrupts->interrupt_flags;
        default:
            return bus.curIo.at(address - 0xFF00);
    }
}

void write_io(MemoryBus *bus, u16 address, u8 value) {
    switch (address) {
        case 0xFF00:
            joypad_write(bus->joypad, value);
            return;
        case 0xFF01:
            bus->curIo.at(0x01) = value;
            return;
        case 0xFF02:
            bus->curIo.at(0x02) = value;
            if (value == 0x81 && bus->serial_output) {
                bus->serial_output((char)bus->curIo.at(0x01));
                bus->curIo.at(0x02) = 0x01;
            }
            return;
        case 0xFF40:
            bus->ppu->lcdc = value;
            return;
        case 0xFF42:
            bus->ppu->scy = value;
            return;
        case 0xFF43:
            bus->ppu->scx = value;
            return;
        case 0xFF44:
            return;
        case 0xFF47:
            bus->ppu->bgp = value;
            return;
        case 0xFF48:
            bus->ppu->obp0 = value;
            return;
        case 0xFF49:
            bus->ppu->obp1 = value;
            return;
        case 0xFF4A:
            bus->ppu->wy = value;
            return;
        case 0xFF4B:
            bus->ppu->wx = value;
            return;
        case 0xFF46: {
            bus->curIo.at(0x46) = value;
            const u16 source_base = (u16)(value << 8);
            for (u16 offset = 0; offset < 0xA0; ++offset) {
                ppu_write_oam(bus->ppu, offset, memory_bus_read_byte(*bus, (u16)(source_base + offset)));
            }
            return;
        }
        case 0xFF04:
            timer_reset_divider(bus->timer);
            return;
        case 0xFF05:
            timer_set_counter(bus->timer, value);
            return;
        case 0xFF06:
            timer_set_modulo(bus->timer, value);
            return;
        case 0xFF07:
            timer_set_control(bus->timer, value);
            return;
        case 0xFF0F:
            bus->interrupts->interrupt_flags = value;
            return;
        default:
            bus->curIo.at(address - 0xFF00) = value;
            return;
    }
}

void memory_bus_init(
    MemoryBus *bus,
    Cartridge *cartridge,
    InterruptController *interrupts,
    Timer *timer,
    Ppu *ppu,
    Joypad *joypad) {
    bus->cartridge = cartridge;
    bus->interrupts = interrupts;
    bus->timer = timer;
    bus->ppu = ppu;
    bus->joypad = joypad;
}

u8 memory_bus_read_byte(const MemoryBus &bus, u16 address) {
    if (address <= 0x7FFF) {
        return read_rom(bus, address);
    }
    if (address >= 0x8000 && address <= 0x9FFF) {
        return ppu_read_vram(*bus.ppu, (u16)(address - 0x8000));
    }
    if (address >= 0xA000 && address <= 0xBFFF) {
        return bus.external_ram_.at(address - 0xA000);
    }
    if (address >= 0xC000 && address <= 0xDFFF) {
        return bus.work_ram_.at(address - 0xC000);
    }
    if (address >= 0xE000 && address <= 0xFDFF) {
        return bus.work_ram_.at(address - 0xE000);
    }
    if (address >= 0xFE00 && address <= 0xFE9F) {
        return ppu_read_oam(*bus.ppu, (u16)(address - 0xFE00));
    }
    if (address >= 0xFEA0 && address <= 0xFEFF) {
        return 0xFF;
    }
    if (address >= 0xFF00 && address <= 0xFF7F) {
        return read_io(bus, address);
    }
    if (address >= 0xFF80 && address <= 0xFFFE) {
        return bus.high_ram_.at(address - 0xFF80);
    }

    return bus.interrupts->interrupt_enable;
}

void memory_bus_write_byte(MemoryBus *bus, u16 address, u8 value) {
    if (address <= 0x7FFF) {
        return;
    }
    if (address >= 0x8000 && address <= 0x9FFF) {
        ppu_write_vram(bus->ppu, (u16)(address - 0x8000), value);
        return;
    }
    if (address >= 0xA000 && address <= 0xBFFF) {
        bus->external_ram_.at(address - 0xA000) = value;
        return;
    }
    if (address >= 0xC000 && address <= 0xDFFF) {
        bus->work_ram_.at(address - 0xC000) = value;
        return;
    }
    if (address >= 0xE000 && address <= 0xFDFF) {
        bus->work_ram_.at(address - 0xE000) = value;
        return;
    }
    if (address >= 0xFE00 && address <= 0xFE9F) {
        ppu_write_oam(bus->ppu, (u16)(address - 0xFE00), value);
        return;
    }
    if (address >= 0xFEA0 && address <= 0xFEFF) {
        return;
    }
    if (address >= 0xFF00 && address <= 0xFF7F) {
        write_io(bus, address, value);
        return;
    }
    if (address >= 0xFF80 && address <= 0xFFFE) {
        bus->high_ram_.at(address - 0xFF80) = value;
        return;
    }

    bus->interrupts->interrupt_enable = value;
}

u16 memory_bus_read_word(const MemoryBus &bus, u16 address) {
    const u8 low = memory_bus_read_byte(bus, address);
    const u8 high = memory_bus_read_byte(bus, (u16)(address + 1));
    return (u16)(low | (high << 8));
}

void memory_bus_write_word(MemoryBus *bus, u16 address, u16 value) {
    memory_bus_write_byte(bus, address, (u8)(value & 0xFF));
    memory_bus_write_byte(bus, (u16)(address + 1), (u8)(value >> 8));
}
