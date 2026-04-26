#include "sdl_test_window.hpp"

#include "cartridge.hpp"

#include <SDL.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

constexpr int kFramebufferWidth = 160;
constexpr int kFramebufferHeight = 144;
constexpr int kScale = 3;
constexpr int kPadding = 16;
constexpr int kTextScale = 2;
constexpr int kSmallTextScale = 1;
constexpr int kGlyphWidth = 8;
constexpr int kGlyphHeight = 8;
constexpr int kTextColumns = 38;
constexpr int kTextRows = 12;
constexpr int kTextPanelWidth = kTextColumns * kGlyphWidth * kTextScale;
constexpr int kTextPanelHeight = kTextRows * kGlyphHeight * kTextScale;
constexpr int kWindowWidth = kPadding * 3 + kFramebufferWidth * kScale + kTextPanelWidth;
constexpr int kWindowHeight =
    std::max(kPadding * 2 + kFramebufferHeight * kScale, kPadding * 2 + kTextPanelHeight);
constexpr int kBatchSteps = 500;
constexpr int kIdleDelayMs = 16;

constexpr int kDashboardColumns = 3;
constexpr int kDashboardTileWidth = 360;
constexpr int kDashboardTileHeight = 150;
constexpr int kDashboardWindowWidth = kPadding * (kDashboardColumns + 1) + kDashboardTileWidth * kDashboardColumns;

constexpr std::array<uint32_t, 4> kPalette = {
    0xFFE8F6D4u,
    0xFFB8D08Cu,
    0xFF6C8C54u,
    0xFF2C3C24u,
};

// https://www.pcjs.org/machines/pcx86/ibm/video/cga/
constexpr std::array<std::array<uint8_t, 8>, 128> kFont = {{{{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}, {{0x7E, 0x81, 0xA5, 0x81, 0xBD, 0x99, 0x81, 0x7E}}, {{0x7E, 0xFF, 0xDB, 0xFF, 0xC3, 0xE7, 0xFF, 0x7E}}, {{0x6C, 0xFE, 0xFE, 0xFE, 0x7C, 0x38, 0x10, 0x00}}, {{0x10, 0x38, 0x7C, 0xFE, 0x7C, 0x38, 0x10, 0x00}}, {{0x38, 0x7C, 0x38, 0xFE, 0xFE, 0x92, 0x10, 0x7C}}, {{0x10, 0x38, 0x7C, 0xFE, 0xFE, 0x10, 0x10, 0x38}}, {{0x00, 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x00, 0x00}}, {{0xFF, 0xFF, 0xE7, 0xC3, 0xC3, 0xE7, 0xFF, 0xFF}}, {{0x00, 0x3C, 0x66, 0x42, 0x42, 0x66, 0x3C, 0x00}}, {{0xFF, 0xC3, 0x99, 0xBD, 0xBD, 0x99, 0xC3, 0xFF}}, {{0x0F, 0x07, 0x0F, 0x7D, 0xCC, 0xCC, 0xCC, 0x78}}, {{0x3C, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x7E, 0x18}}, {{0x3F, 0x33, 0x3F, 0x30, 0x30, 0x70, 0xF0, 0xE0}}, {{0x7F, 0x63, 0x7F, 0x63, 0x63, 0x67, 0xE6, 0xC0}}, {{0x99, 0x5A, 0x3C, 0xE7, 0xE7, 0x3C, 0x5A, 0x99}}, {{0x80, 0xE0, 0xF8, 0xFE, 0xF8, 0xE0, 0x80, 0x00}}, {{0x02, 0x0E, 0x3E, 0xFE, 0x3E, 0x0E, 0x02, 0x00}}, {{0x18, 0x3C, 0x7E, 0x18, 0x18, 0x7E, 0x3C, 0x18}}, {{0x66, 0x66, 0x66, 0x66, 0x66, 0x00, 0x66, 0x00}}, {{0x7F, 0xDB, 0xDB, 0x7B, 0x1B, 0x1B, 0x1B, 0x00}}, {{0x3E, 0x63, 0x38, 0x6C, 0x6C, 0x38, 0xCC, 0x78}}, {{0x00, 0x00, 0x00, 0x00, 0x7E, 0x7E, 0x7E, 0x00}}, {{0x18, 0x3C, 0x7E, 0x18, 0x7E, 0x3C, 0x18, 0xFF}}, {{0x18, 0x3C, 0x7E, 0x18, 0x18, 0x18, 0x18, 0x00}}, {{0x18, 0x18, 0x18, 0x18, 0x7E, 0x3C, 0x18, 0x00}}, {{0x00, 0x18, 0x0C, 0xFE, 0x0C, 0x18, 0x00, 0x00}}, {{0x00, 0x30, 0x60, 0xFE, 0x60, 0x30, 0x00, 0x00}}, {{0x00, 0x00, 0xC0, 0xC0, 0xC0, 0xFE, 0x00, 0x00}}, {{0x00, 0x24, 0x66, 0xFF, 0x66, 0x24, 0x00, 0x00}}, {{0x00, 0x18, 0x3C, 0x7E, 0xFF, 0xFF, 0x00, 0x00}}, {{0x00, 0xFF, 0xFF, 0x7E, 0x3C, 0x18, 0x00, 0x00}}, {{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}, {{0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00}}, {{0x6C, 0x6C, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00}}, {{0x6C, 0x6C, 0xFE, 0x6C, 0xFE, 0x6C, 0x6C, 0x00}}, {{0x18, 0x3E, 0x60, 0x3C, 0x06, 0x7C, 0x18, 0x00}}, {{0x00, 0xC6, 0xCC, 0x18, 0x30, 0x66, 0xC6, 0x00}}, {{0x38, 0x6C, 0x38, 0x76, 0xDC, 0xCC, 0x76, 0x00}}, {{0x30, 0x30, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00}}, {{0x0C, 0x18, 0x30, 0x30, 0x30, 0x18, 0x0C, 0x00}}, {{0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x18, 0x30, 0x00}}, {{0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00}}, {{0x00, 0x18, 0x18, 0x7E, 0x18, 0x18, 0x00, 0x00}}, {{0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x30, 0x00}}, {{0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00}}, {{0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00}}, {{0x06, 0x0C, 0x18, 0x30, 0x60, 0xC0, 0x80, 0x00}}, {{0x7C, 0xC6, 0xCE, 0xD6, 0xE6, 0xC6, 0x7C, 0x00}}, {{0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00}}, {{0x7C, 0xC6, 0x06, 0x1C, 0x70, 0xC0, 0xFE, 0x00}}, {{0x7C, 0xC6, 0x06, 0x3C, 0x06, 0xC6, 0x7C, 0x00}}, {{0x1C, 0x3C, 0x6C, 0xCC, 0xFE, 0x0C, 0x1E, 0x00}}, {{0xFE, 0xC0, 0xFC, 0x06, 0x06, 0xC6, 0x7C, 0x00}}, {{0x3C, 0x60, 0xC0, 0xFC, 0xC6, 0xC6, 0x7C, 0x00}}, {{0xFE, 0xC6, 0x0C, 0x18, 0x30, 0x30, 0x30, 0x00}}, {{0x7C, 0xC6, 0xC6, 0x7C, 0xC6, 0xC6, 0x7C, 0x00}}, {{0x7C, 0xC6, 0xC6, 0x7E, 0x06, 0x0C, 0x78, 0x00}}, {{0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x00}}, {{0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x30, 0x00}}, {{0x0E, 0x18, 0x30, 0x60, 0x30, 0x18, 0x0E, 0x00}}, {{0x00, 0x00, 0x7E, 0x00, 0x7E, 0x00, 0x00, 0x00}}, {{0x70, 0x18, 0x0C, 0x06, 0x0C, 0x18, 0x70, 0x00}}, {{0x7C, 0xC6, 0x0C, 0x18, 0x18, 0x00, 0x18, 0x00}}, {{0x7C, 0xC6, 0xDE, 0xDE, 0xDE, 0xC0, 0x78, 0x00}}, {{0x38, 0x6C, 0xC6, 0xC6, 0xFE, 0xC6, 0xC6, 0x00}}, {{0xFC, 0x66, 0x66, 0x7C, 0x66, 0x66, 0xFC, 0x00}}, {{0x3C, 0x66, 0xC0, 0xC0, 0xC0, 0x66, 0x3C, 0x00}}, {{0xF8, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0xF8, 0x00}}, {{0xFE, 0x62, 0x68, 0x78, 0x68, 0x62, 0xFE, 0x00}}, {{0xFE, 0x62, 0x68, 0x78, 0x68, 0x60, 0xF0, 0x00}}, {{0x3C, 0x66, 0xC0, 0xC0, 0xCE, 0x66, 0x3E, 0x00}}, {{0xC6, 0xC6, 0xC6, 0xFE, 0xC6, 0xC6, 0xC6, 0x00}}, {{0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00}}, {{0x1E, 0x0C, 0x0C, 0x0C, 0xCC, 0xCC, 0x78, 0x00}}, {{0xE6, 0x66, 0x6C, 0x78, 0x6C, 0x66, 0xE6, 0x00}}, {{0xF0, 0x60, 0x60, 0x60, 0x62, 0x66, 0xFE, 0x00}}, {{0xC6, 0xEE, 0xFE, 0xFE, 0xD6, 0xC6, 0xC6, 0x00}}, {{0xC6, 0xE6, 0xF6, 0xDE, 0xCE, 0xC6, 0xC6, 0x00}}, {{0x7C, 0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0x7C, 0x00}}, {{0xFC, 0x66, 0x66, 0x7C, 0x60, 0x60, 0xF0, 0x00}}, {{0x7C, 0xC6, 0xC6, 0xC6, 0xD6, 0xCC, 0x76, 0x00}}, {{0xFC, 0x66, 0x66, 0x7C, 0x6C, 0x66, 0xE6, 0x00}}, {{0x7C, 0xC6, 0xE0, 0x7C, 0x0E, 0xC6, 0x7C, 0x00}}, {{0x7E, 0x7E, 0x5A, 0x18, 0x18, 0x18, 0x3C, 0x00}}, {{0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0x7C, 0x00}}, {{0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0x6C, 0x38, 0x00}}, {{0xC6, 0xC6, 0xC6, 0xD6, 0xFE, 0xEE, 0xC6, 0x00}}, {{0xC6, 0xC6, 0x6C, 0x38, 0x38, 0x6C, 0xC6, 0x00}}, {{0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x3C, 0x00}}, {{0xFE, 0xC6, 0x8C, 0x18, 0x32, 0x66, 0xFE, 0x00}}, {{0x78, 0x60, 0x60, 0x60, 0x60, 0x60, 0x78, 0x00}}, {{0xC0, 0x60, 0x30, 0x18, 0x0C, 0x06, 0x02, 0x00}}, {{0x78, 0x18, 0x18, 0x18, 0x18, 0x18, 0x78, 0x00}}, {{0x10, 0x38, 0x6C, 0xC6, 0x00, 0x00, 0x00, 0x00}}, {{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF}}, {{0x30, 0x18, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00}}, {{0x00, 0x00, 0x7C, 0x06, 0x7E, 0xC6, 0x7E, 0x00}}, {{0xE0, 0x60, 0x7C, 0x66, 0x66, 0x66, 0xDC, 0x00}}, {{0x00, 0x00, 0x7C, 0xC6, 0xC0, 0xC6, 0x7C, 0x00}}, {{0x1C, 0x0C, 0x7C, 0xCC, 0xCC, 0xCC, 0x76, 0x00}}, {{0x00, 0x00, 0x7C, 0xC6, 0xFE, 0xC0, 0x7C, 0x00}}, {{0x38, 0x6C, 0x60, 0xF0, 0x60, 0x60, 0xF0, 0x00}}, {{0x00, 0x00, 0x76, 0xCC, 0xCC, 0x7C, 0x0C, 0xF8}}, {{0xE0, 0x60, 0x6C, 0x76, 0x66, 0x66, 0xE6, 0x00}}, {{0x18, 0x00, 0x38, 0x18, 0x18, 0x18, 0x3C, 0x00}}, {{0x0C, 0x00, 0x0C, 0x0C, 0x0C, 0xCC, 0xCC, 0x78}}, {{0xE0, 0x60, 0x66, 0x6C, 0x78, 0x6C, 0xE6, 0x00}}, {{0x38, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00}}, {{0x00, 0x00, 0xEC, 0xFE, 0xD6, 0xD6, 0xC6, 0x00}}, {{0x00, 0x00, 0xDC, 0x66, 0x66, 0x66, 0x66, 0x00}}, {{0x00, 0x00, 0x7C, 0xC6, 0xC6, 0xC6, 0x7C, 0x00}}, {{0x00, 0x00, 0xDC, 0x66, 0x66, 0x7C, 0x60, 0xF0}}, {{0x00, 0x00, 0x76, 0xCC, 0xCC, 0x7C, 0x0C, 0x1E}}, {{0x00, 0x00, 0xDC, 0x76, 0x60, 0x60, 0xF0, 0x00}}, {{0x00, 0x00, 0x7E, 0xC0, 0x7C, 0x06, 0xFC, 0x00}}, {{0x10, 0x30, 0x7C, 0x30, 0x30, 0x36, 0x1C, 0x00}}, {{0x00, 0x00, 0xCC, 0xCC, 0xCC, 0xCC, 0x76, 0x00}}, {{0x00, 0x00, 0xC6, 0xC6, 0xC6, 0x6C, 0x38, 0x00}}, {{0x00, 0x00, 0xC6, 0xD6, 0xD6, 0xFE, 0x6C, 0x00}}, {{0x00, 0x00, 0xC6, 0x6C, 0x38, 0x6C, 0xC6, 0x00}}, {{0x00, 0x00, 0xC6, 0xC6, 0xC6, 0x7E, 0x06, 0xFC}}, {{0x00, 0x00, 0xFE, 0x4C, 0x18, 0x32, 0xFE, 0x00}}, {{0x0E, 0x18, 0x18, 0x70, 0x18, 0x18, 0x0E, 0x00}}, {{0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00}}, {{0x70, 0x18, 0x18, 0x0E, 0x18, 0x18, 0x70, 0x00}}, {{0x76, 0xDC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}, {{0x00, 0x10, 0x38, 0x6C, 0xC6, 0xC6, 0xFE, 0x00}}}};

struct SdlSession {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    ~SdlSession() {
        if (renderer != nullptr) {
            SDL_DestroyRenderer(renderer);
        }
        if (window != nullptr) {
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
    }
};

struct SingleTestView {
    SDL_Texture *framebuffer_texture = nullptr;

    ~SingleTestView() {
        if (framebuffer_texture != nullptr) {
            SDL_DestroyTexture(framebuffer_texture);
        }
    }
};

struct DashboardTest {
    std::string rom_path;
    std::string label;
    std::string serial_text;
    GameBoy gameboy;
    bool finished = false;
    int executed_steps = 0;
};

enum class TestStatus {
    Running,
    Passed,
    Failed,
    Done,
};

std::string sanitize_serial_char(char c) {
    if (c == '\r') {
        return "";
    }
    if (c == '\n' || (c >= 32 && c <= 126)) {
        return std::string(1, c);
    }
    return "?";
}

void append_serial_text(std::string *text, char c) {
    const std::string chunk = sanitize_serial_char(c);
    if (chunk.empty()) {
        return;
    }

    text->append(chunk);
    constexpr size_t kMaxChars = 2048;
    if (text->size() > kMaxChars) {
        text->erase(0, text->size() - kMaxChars);
    }
}

TestStatus get_test_status(const std::string &text) {
    if (text.find("Failed") != std::string::npos) {
        return TestStatus::Failed;
    }
    if (text.find("Passed") != std::string::npos) {
        return TestStatus::Passed;
    }
    if (text.find("Done") != std::string::npos) {
        return TestStatus::Done;
    }
    return TestStatus::Running;
}

bool serial_output_finished(const std::string &text) {
    return get_test_status(text) != TestStatus::Running;
}

std::string status_label(TestStatus status) {
    switch (status) {
    case TestStatus::Passed:
        return "PASSED";
    case TestStatus::Failed:
        return "FAILED";
    case TestStatus::Done:
        return "DONE";
    case TestStatus::Running:
    default:
        return "RUNNING";
    }
}

std::vector<std::string> wrap_text(const std::string &text, int max_columns, int max_rows) {
    std::vector<std::string> lines;
    std::string current_line;

    for (char c : text) {
        if (c == '\n') {
            lines.push_back(current_line);
            current_line.clear();
            continue;
        }

        current_line.push_back(c);
        if ((int)current_line.size() >= max_columns) {
            lines.push_back(current_line);
            current_line.clear();
        }
    }

    lines.push_back(current_line);
    while ((int)lines.size() > max_rows) {
        lines.erase(lines.begin());
    }
    return lines;
}

std::string trim_to_fit(const std::string &text, int max_columns) {
    if ((int)text.size() <= max_columns) {
        return text;
    }
    return text.substr(0, (size_t)std::max(0, max_columns - 3)) + "...";
}

std::string hex_byte(uint8_t value) {
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string text = "00";
    text[0] = digits[value >> 4];
    text[1] = digits[value & 0x0F];
    return text;
}

std::string basename_only(const std::string &path) {
    return fs::path(path).filename().string();
}

std::string latest_line(const std::string &text) {
    if (text.empty()) {
        return "(no serial output yet)";
    }

    std::vector<std::string> lines = wrap_text(text, 200, 200);
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
        if (!it->empty()) {
            return *it;
        }
    }
    return "(no serial output yet)";
}

bool key_to_joypad_button(SDL_Keycode key, JoypadButton *button) {
    switch (key) {
    case SDLK_RIGHT:
        *button = JoypadButton::Right;
        return true;
    case SDLK_LEFT:
        *button = JoypadButton::Left;
        return true;
    case SDLK_UP:
        *button = JoypadButton::Up;
        return true;
    case SDLK_DOWN:
        *button = JoypadButton::Down;
        return true;
    case SDLK_z:
        *button = JoypadButton::A;
        return true;
    case SDLK_x:
        *button = JoypadButton::B;
        return true;
    case SDLK_RSHIFT:
    case SDLK_BACKSPACE:
        *button = JoypadButton::Select;
        return true;
    case SDLK_RETURN:
        *button = JoypadButton::Start;
        return true;
    default:
        return false;
    }
}

void handle_joypad_key_event(GameBoy *gameboy, const SDL_KeyboardEvent &key_event, bool pressed) {
    if (key_event.repeat != 0) {
        return;
    }

    JoypadButton button;
    if (key_to_joypad_button(key_event.keysym.sym, &button)) {
        joypad_set_button(&gameboy->curJoypad, button, pressed);
    }
}

void draw_filled_rect(SDL_Renderer *renderer, int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderFillRect(renderer, &rect);
}

void draw_rect_outline(SDL_Renderer *renderer, int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

void draw_glyph(SDL_Renderer *renderer, char c, int origin_x, int origin_y, int scale) {
    const uint8_t index = static_cast<uint8_t>(c);
    for (int row = 0; row < kGlyphHeight; ++row) {
        const uint8_t bits = kFont[index][row];
        for (int col = 0; col < kGlyphWidth; ++col) {
            if (((bits >> col) & 1U) == 0) {
                continue;
            }

            SDL_Rect pixel{
                origin_x + (kGlyphWidth - 1 - col) * scale,
                origin_y + row * scale,
                scale,
                scale,
            };
            SDL_RenderFillRect(renderer, &pixel);
        }
    }
}

void draw_text(SDL_Renderer *renderer, const std::string &text, int origin_x, int origin_y, int scale) {
    int x = origin_x;
    for (char c : text) {
        draw_glyph(renderer, c, x, origin_y, scale);
        x += kGlyphWidth * scale;
    }
}

void update_framebuffer_texture(SDL_Texture *texture, const Ppu &ppu) {
    std::array<uint32_t, kFramebufferWidth * kFramebufferHeight> pixels{};
    const auto &fb = ppu_get_framebuffer(ppu);
    for (size_t i = 0; i < fb.size(); ++i) {
        pixels[i] = kPalette[fb[i] & 0x3];
    }

    SDL_UpdateTexture(texture, nullptr, pixels.data(), kFramebufferWidth * (int)sizeof(uint32_t));
}

SdlSession create_session(const std::string &title, int width, int height) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        throw std::runtime_error("SDL_Init failed: " + std::string(SDL_GetError()));
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    SdlSession session;
    session.window = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN);
    if (session.window == nullptr) {
        throw std::runtime_error("SDL_CreateWindow failed: " + std::string(SDL_GetError()));
    }

    session.renderer = SDL_CreateRenderer(session.window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (session.renderer == nullptr) {
        throw std::runtime_error("SDL_CreateRenderer failed: " + std::string(SDL_GetError()));
    }

    return session;
}

SingleTestView create_single_test_view(SDL_Renderer *renderer) {
    SingleTestView view;
    view.framebuffer_texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        kFramebufferWidth,
        kFramebufferHeight);
    if (view.framebuffer_texture == nullptr) {
        throw std::runtime_error("SDL_CreateTexture failed: " + std::string(SDL_GetError()));
    }
    return view;
}

void render_single_test_window(
    SdlSession &sdl,
    SingleTestView &view,
    const GameBoy &gameboy,
    const std::string &rom_path,
    const std::string &serial_text,
    int executed_steps,
    int total_steps,
    bool finished) {
    update_framebuffer_texture(view.framebuffer_texture, gameboy.curPpu);

    SDL_SetRenderDrawColor(sdl.renderer, 17, 24, 28, 255);
    SDL_RenderClear(sdl.renderer);

    draw_filled_rect(
        sdl.renderer,
        kPadding - 4,
        kPadding - 4,
        kFramebufferWidth * kScale + 8,
        kFramebufferHeight * kScale + 8,
        61,
        82,
        55);
    SDL_Rect framebuffer_rect{kPadding, kPadding, kFramebufferWidth * kScale, kFramebufferHeight * kScale};
    SDL_RenderCopy(sdl.renderer, view.framebuffer_texture, nullptr, &framebuffer_rect);

    const int panel_x = kPadding * 2 + kFramebufferWidth * kScale;
    draw_filled_rect(sdl.renderer, panel_x, kPadding, kTextPanelWidth, kTextPanelHeight, 31, 40, 48);

    SDL_SetRenderDrawColor(sdl.renderer, 220, 235, 220, 255);
    draw_text(sdl.renderer, "BLARGG TEST", panel_x + 12, kPadding + 12, kTextScale);
    draw_text(sdl.renderer, finished ? "STATUS: COMPLETE" : "STATUS: RUNNING", panel_x + 12, kPadding + 36, kTextScale);

    std::string progress = "STEPS: " + std::to_string(executed_steps);
    if (total_steps > 0) {
        progress += "/" + std::to_string(total_steps);
    } else {
        progress += "/OPEN";
    }
    draw_text(sdl.renderer, progress, panel_x + 12, kPadding + 60, kTextScale);

    const bool sprites_enabled = (gameboy.curPpu.lcdc & (1 << 1)) != 0;
    const std::string ppu_line =
        "LCDC:" + hex_byte(gameboy.curPpu.lcdc) +
        " LY:" + std::to_string(gameboy.curPpu.ly) +
        " OBJ:" + (sprites_enabled ? "ON" : "OFF");
    draw_text(sdl.renderer, ppu_line, panel_x + 12, kPadding + 84, kSmallTextScale);

    draw_text(sdl.renderer, "ROM:", panel_x + 12, kPadding + 108, kTextScale);
    draw_text(sdl.renderer, basename_only(rom_path), panel_x + 12, kPadding + 132, kTextScale);

    const auto lines = wrap_text(
        serial_text.empty() ? "(no serial output yet)" : serial_text,
        kTextColumns,
        kTextRows);
    int text_y = kPadding + 164;
    for (const std::string &line : lines) {
        draw_text(sdl.renderer, line, panel_x + 12, text_y, kTextScale);
        text_y += kGlyphHeight * kTextScale + 2;
    }

    SDL_RenderPresent(sdl.renderer);
}

std::vector<DashboardTest> load_dashboard_tests(const std::string &rom_dir) {
    std::vector<fs::path> roms;
    for (const fs::directory_entry &entry : fs::directory_iterator(rom_dir)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".gb") {
            continue;
        }
        roms.push_back(entry.path());
    }
    std::sort(roms.begin(), roms.end());

    if (roms.empty()) {
        throw std::runtime_error("no .gb files found in " + rom_dir + ". Run make blargg-cpu-instrs first.");
    }

    std::vector<DashboardTest> tests;
    tests.reserve(roms.size());
    for (const fs::path &rom : roms) {
        tests.emplace_back();
        DashboardTest &test = tests.back();
        test.rom_path = rom.string();
        test.label = rom.stem().string();
        Cartridge cartridge = cartridge_load(test.rom_path);
        gameboy_init(&test.gameboy, std::move(cartridge));
        test.gameboy.curBus.serial_output = [&test](char c) {
            append_serial_text(&test.serial_text, c);
        };
    }

    return tests;
}

void render_dashboard_tile(SDL_Renderer *renderer, const DashboardTest &test, int x, int y, int total_steps) {
    const TestStatus status = get_test_status(test.serial_text);
    uint8_t accent_r = 83;
    uint8_t accent_g = 117;
    uint8_t accent_b = 98;
    if (status == TestStatus::Passed) {
        accent_r = 84;
        accent_g = 154;
        accent_b = 93;
    } else if (status == TestStatus::Failed) {
        accent_r = 170;
        accent_g = 74;
        accent_b = 74;
    } else if (status == TestStatus::Done) {
        accent_r = 153;
        accent_g = 133;
        accent_b = 72;
    }

    draw_filled_rect(renderer, x, y, kDashboardTileWidth, kDashboardTileHeight, 28, 35, 42);
    draw_rect_outline(renderer, x, y, kDashboardTileWidth, kDashboardTileHeight, accent_r, accent_g, accent_b);
    draw_filled_rect(renderer, x, y, kDashboardTileWidth, 10, accent_r, accent_g, accent_b);

    SDL_SetRenderDrawColor(renderer, 226, 237, 224, 255);
    draw_text(renderer, trim_to_fit(test.label, 28), x + 12, y + 18, kTextScale);
    draw_text(renderer, "STATUS: " + status_label(status), x + 12, y + 44, kSmallTextScale);

    std::string steps_line = "STEPS: " + std::to_string(test.executed_steps);
    if (total_steps > 0) {
        steps_line += "/" + std::to_string(total_steps);
    } else {
        steps_line += "/OPEN";
    }
    draw_text(renderer, steps_line, x + 12, y + 60, kSmallTextScale);

    draw_text(renderer, "LAST:", x + 12, y + 82, kSmallTextScale);
    const auto lines = wrap_text(latest_line(test.serial_text), 40, 3);
    int line_y = y + 96;
    for (const std::string &line : lines) {
        draw_text(renderer, trim_to_fit(line, 40), x + 12, line_y, kSmallTextScale);
        line_y += kGlyphHeight * kSmallTextScale + 2;
    }
}

void render_dashboard_window(SdlSession &sdl, const std::vector<DashboardTest> &tests, int total_steps) {
    SDL_SetRenderDrawColor(sdl.renderer, 15, 20, 24, 255);
    SDL_RenderClear(sdl.renderer);

    SDL_SetRenderDrawColor(sdl.renderer, 230, 236, 230, 255);
    draw_text(sdl.renderer, "CPU INSTRS DASHBOARD", kPadding, kPadding, kTextScale);

    int passed = 0;
    int failed = 0;
    int running = 0;
    for (const DashboardTest &test : tests) {
        switch (get_test_status(test.serial_text)) {
        case TestStatus::Passed:
            ++passed;
            break;
        case TestStatus::Failed:
            ++failed;
            break;
        case TestStatus::Running:
            ++running;
            break;
        case TestStatus::Done:
            break;
        }
    }

    draw_text(
        sdl.renderer,
        "RUNNING " + std::to_string(running) + "  PASSED " + std::to_string(passed) + "  FAILED " + std::to_string(failed),
        kPadding,
        kPadding + 28,
        kSmallTextScale);

    const int tile_top = kPadding + 52;
    for (size_t i = 0; i < tests.size(); ++i) {
        const int col = (int)(i % kDashboardColumns);
        const int row = (int)(i / kDashboardColumns);
        const int x = kPadding + col * (kDashboardTileWidth + kPadding);
        const int y = tile_top + row * (kDashboardTileHeight + kPadding);
        render_dashboard_tile(sdl.renderer, tests[i], x, y, total_steps);
    }

    SDL_RenderPresent(sdl.renderer);
}

void run_sdl_test_window(GameBoy *gameboy, int total_steps, const std::string &rom_path) {
    SdlSession sdl = create_session("Game Boy Test - " + rom_path, kWindowWidth, kWindowHeight);
    SingleTestView view = create_single_test_view(sdl.renderer);
    std::string serial_text;
    gameboy->curBus.serial_output = [&serial_text](char c) {
        append_serial_text(&serial_text, c);
    };

    bool running = true;
    bool finished = false;
    int executed_steps = 0;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event) != 0) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                handle_joypad_key_event(gameboy, event.key, true);
            } else if (event.type == SDL_KEYUP) {
                handle_joypad_key_event(gameboy, event.key, false);
            }
        }

        if (!finished) {
            int batch = kBatchSteps;
            if (total_steps > 0) {
                const int remaining_steps = total_steps - executed_steps;
                batch = std::min(kBatchSteps, remaining_steps);
            }

            if (batch > 0) {
                gameboy_run_steps(gameboy, batch);
                executed_steps += batch;
            }

            if ((total_steps > 0 && executed_steps >= total_steps) || serial_output_finished(serial_text)) {
                finished = true;
            }
        }

        render_single_test_window(sdl, view, *gameboy, rom_path, serial_text, executed_steps, total_steps, finished);

        if (finished) {
            SDL_Delay(kIdleDelayMs);
        }
    }
}

void run_sdl_cpu_instrs_dashboard(const std::string &rom_dir, int total_steps) {
    std::vector<DashboardTest> tests = load_dashboard_tests(rom_dir);
    const int rows = (int)((tests.size() + kDashboardColumns - 1) / kDashboardColumns);
    const int dashboard_height = kPadding * 2 + 52 + rows * kDashboardTileHeight + std::max(0, rows - 1) * kPadding;
    SdlSession sdl = create_session("CPU Instrs Dashboard", kDashboardWindowWidth, dashboard_height);

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event) != 0) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        bool all_finished = true;
        for (DashboardTest &test : tests) {
            if (test.finished) {
                continue;
            }

            all_finished = false;
            int batch = kBatchSteps;
            if (total_steps > 0) {
                const int remaining_steps = total_steps - test.executed_steps;
                batch = std::min(kBatchSteps, remaining_steps);
            }

            if (batch > 0) {
                gameboy_run_steps(&test.gameboy, batch);
                test.executed_steps += batch;
            }

            if ((total_steps > 0 && test.executed_steps >= total_steps) || serial_output_finished(test.serial_text)) {
                test.finished = true;
            }
        }

        render_dashboard_window(sdl, tests, total_steps);

        if (all_finished) {
            SDL_Delay(kIdleDelayMs);
        }
    }
}
