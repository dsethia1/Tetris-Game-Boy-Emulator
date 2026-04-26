#pragma once

#include "types.hpp"

#include <string>
#include <vector>

struct Cartridge {
    std::vector<u8> rom;
    std::string title;
    u8 cartridge_type = 0;
    u8 rom_size_code = 0;
    u8 ram_size_code = 0;
};

Cartridge cartridge_load(const std::string& path);
std::string cartridge_type_name(const Cartridge& cartridge);
