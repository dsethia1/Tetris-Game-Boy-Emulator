#include "cartridge.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

using namespace std;

string read_title(const vector<u8> &rom) {
    constexpr size_t title_start = 0x0134;
    constexpr size_t title_end = 0x0144;
    auto begin = rom.begin() + title_start;
    auto end = rom.begin() + title_end;
    auto terminator = find(begin, end, 0);
    string title(begin, terminator);

    if (title.empty()) {
        return "(untitled)";
    }

    return title;
}

Cartridge make_cartridge(vector<u8> rom) {
    Cartridge cartridge;
    cartridge.rom = std::move(rom);
    cartridge.title = read_title(cartridge.rom);
    cartridge.cartridge_type = cartridge.rom.at(0x0147);
    cartridge.rom_size_code = cartridge.rom.at(0x0148);
    cartridge.ram_size_code = cartridge.rom.at(0x0149);
    return cartridge;
}

Cartridge cartridge_load(const string &path) {
    ifstream file(path, ios::binary);
    if (!file) {
        throw runtime_error("could not open ROM: " + path);
    }

    vector<u8> rom{
        istreambuf_iterator<char>(file),
        istreambuf_iterator<char>()};

    if (rom.size() < 0x150) {
        throw runtime_error("ROM is too small to contain a valid Game Boy header");
    }

    Cartridge cartridge = make_cartridge(std::move(rom));
    const u8 type = cartridge.cartridge_type;
    if (type != 0x00 && type != 0x01 && type != 0x02 && type != 0x03 &&
        type != 0x08 && type != 0x09) {
        throw runtime_error("unsupported cartridge type for mapper-0 skeleton");
    }

    return cartridge;
}

string cartridge_type_name(const Cartridge &cartridge) {
    switch (cartridge.cartridge_type) {
    case 0x00:
        return "ROM ONLY";
    case 0x08:
        return "ROM+RAM";
    case 0x09:
        return "ROM+RAM+BATTERY";
    default:
        return "Unsupported for initial mapper-0 skeleton";
    }
}
