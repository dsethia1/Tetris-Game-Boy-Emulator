#pragma once

#include "gameboy.hpp"

#include <string>

void run_sdl_test_window(GameBoy *gameboy, int total_steps, const std::string &rom_path);
void run_sdl_cpu_instrs_dashboard(const std::string &rom_dir, int total_steps);
