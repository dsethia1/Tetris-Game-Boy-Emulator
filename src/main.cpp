#include "cartridge.hpp"
#include "gameboy.hpp"
#include "sdl_test_window.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

using namespace std;

int parse_step_count(int argc, char **argv) {
    for (int i = 2; i < argc - 1; ++i) {
        if (string(argv[i]) == "--steps") {
            return stoi(argv[i + 1]);
        }
    }

    return 0;
}

string parse_dump_frame_ascii_path(int argc, char **argv) {
    for (int i = 2; i < argc - 1; ++i) {
        if (string(argv[i]) == "--dump-frame-ascii") {
            return argv[i + 1];
        }
    }

    return "";
}

bool parse_vram_demo_enabled(int argc, char **argv) {
    for (int i = 2; i < argc; ++i) {
        if (string(argv[i]) == "--vram-demo") {
            return true;
        }
    }

    return false;
}

bool parse_sprite_demo_enabled(int argc, char **argv) {
    for (int i = 2; i < argc; ++i) {
        if (string(argv[i]) == "--sprite-demo") {
            return true;
        }
    }

    return false;
}

bool parse_sdl_test_window_enabled(int argc, char **argv) {
    for (int i = 2; i < argc; ++i) {
        if (string(argv[i]) == "--sdl-test-window") {
            return true;
        }
    }

    return false;
}

bool parse_sdl_cpu_instrs_dashboard_enabled(int argc, char **argv) {
    for (int i = 2; i < argc; ++i) {
        if (string(argv[i]) == "--sdl-cpu-instrs-dashboard") {
            return true;
        }
    }

    return false;
}

void populate_vram_demo(GameBoy *gameboy) {
    auto write_vram = [&](u16 vram_offset, u8 value) {
        memory_bus_write_byte(&gameboy->curBus, (u16)(0x8000 + vram_offset), value);
    };

    auto write_bg_map_entry = [&](u16 map_offset, u8 tile_index) {
        memory_bus_write_byte(&gameboy->curBus, (u16)(0x9800 + map_offset), tile_index);
    };

    for (u16 i = 0; i < 16; ++i) {
        write_vram(i, 0x00);
    }

    for (int row = 0; row < 8; ++row) {
        write_vram((u16)(0x0010 + row * 2), 0xAA);
        write_vram((u16)(0x0010 + row * 2 + 1), 0x00);
    }

    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 32; ++x) {
            const u8 tile = ((x + y) & 1) ? 1 : 0;
            write_bg_map_entry((u16)(y * 32 + x), tile);
        }
    }
}

void populate_sprite_demo(GameBoy *gameboy) {
    populate_vram_demo(gameboy);

    auto write_byte = [&](u16 address, u8 value) {
        memory_bus_write_byte(&gameboy->curBus, address, value);
    };

    const u8 diamond_rows[8] = {
        0x18,
        0x3C,
        0x7E,
        0xFF,
        0xFF,
        0x7E,
        0x3C,
        0x18,
    };

    for (int row = 0; row < 8; ++row) {
        write_byte((u16)(0x8000 + 0x0020 + row * 2), diamond_rows[row]);
        write_byte((u16)(0x8000 + 0x0020 + row * 2 + 1), diamond_rows[row]);
    }

    write_byte(0xFF40, (u8)(memory_bus_read_byte(gameboy->curBus, 0xFF40) | 0x02));
    write_byte(0xFF48, 0xE4);
    write_byte(0xFE00, 72 + 16);
    write_byte(0xFE01, 80 + 8);
    write_byte(0xFE02, 2);
    write_byte(0xFE03, 0x00);
}

void dump_framebuffer_ascii(const GameBoy &gameboy, const string &path) {
    ofstream out(path);
    if (!out) {
        throw runtime_error("could not open output file: " + path);
    }

    static const char shades[] = {' ', '.', '*', '#'};
    const auto &fb = gameboy.curPpu.framebuffer;
    for (int y = 0; y < 144; ++y) {
        for (int x = 0; x < 160; ++x) {
            const u8 shade = fb.at((size_t)(y * 160 + x)) & 0x3;
            out << shades[shade];
        }
        out << "\n";
    }
}

void print_usage() {
    cout << "Game Boy Emulator Skeleton\n\n";
    cout << "Usage:\n";
    cout << "  build/gameboy path/to/rom.gb [--steps number] [--vram-demo] [--sprite-demo] [--sdl-test-window] "
            "[--sdl-cpu-instrs-dashboard] [--dump-frame-ascii path.txt]\n\n";
    cout << "Current milestone:\n";
    cout << "  ROM loader + memory bus + CPU/register skeleton.\n";
}

int main(int argc, char **argv) {
    if (argc == 1) {
        print_usage();
        return EXIT_SUCCESS;
    }

    try {
        const string rom_path = argv[1];
        const int steps = parse_step_count(argc, argv);
        const bool vram_demo = parse_vram_demo_enabled(argc, argv);
        const bool sprite_demo = parse_sprite_demo_enabled(argc, argv);
        const bool sdl_test_window = parse_sdl_test_window_enabled(argc, argv);
        const bool sdl_cpu_instrs_dashboard = parse_sdl_cpu_instrs_dashboard_enabled(argc, argv);
        const string dump_path = parse_dump_frame_ascii_path(argc, argv);

        if (sdl_cpu_instrs_dashboard) {
            run_sdl_cpu_instrs_dashboard(rom_path, steps);
            return EXIT_SUCCESS;
        }

        Cartridge cartridge = cartridge_load(rom_path);

        cout << "Loaded cartridge:\n";
        cout << "  Title: " << cartridge.title << "\n";
        cout << "  Type: 0x" << hex << setw(2) << setfill('0')
             << (int)cartridge.cartridge_type << dec
             << " (" << cartridge_type_name(cartridge) << ")\n";
        cout << "  ROM size: " << cartridge.rom.size() << " bytes\n";
        cout << "  RAM size code: 0x" << hex << setw(2)
             << (int)cartridge.ram_size_code << dec << "\n";

        GameBoy gameboy;
        gameboy_init(&gameboy, std::move(cartridge));
        gameboy.curBus.serial_output = [](char c) {
            cout << c;
        };

        if (sprite_demo) {
            populate_sprite_demo(&gameboy);
        } else if (vram_demo) {
            populate_vram_demo(&gameboy);
        }

        if (sdl_test_window) {
            run_sdl_test_window(&gameboy, steps, rom_path);
        } else if (steps > 0) {
            cout << "\nRunning " << steps << " CPU step(s)...\n";
            gameboy_run_steps(&gameboy, steps);
            cout << "\nDone.\n";
        }

        if (!dump_path.empty()) {
            dump_framebuffer_ascii(gameboy, dump_path);
            cout << "Wrote ASCII framebuffer dump to " << dump_path << "\n";
        }
    } catch (const exception &error) {
        cerr << "error: " << error.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
