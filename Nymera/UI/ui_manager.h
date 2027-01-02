#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <vector>
#include <functional>
#include <string>

// ==========================================
// Type Definitions
// ==========================================
using Fn = std::function<void()>;

struct Item {
    enum class Type { Button, Text, TextBox, Input, InputBox } type;
    std::string text;
    float x, y, w, h;
    Fn onClick;                      // only buttons use it
};

using Page = std::vector<Item>;

// ==========================================
// Function Prototypes
// ==========================================
int platform_add_button(const char* label, int x, int y, int w, int h, Fn onClick);
void platform_clear_page();
int platform_item_count();
std::string platform_get_text(int i);
void platform_clear_text(int i);
void platform_switch_page(const Page& page);
void platform_toggle_theme();
bool platform_is_dark_mode();
bool platform_create_window(int width, int height, const char* title);
void platform_update_window();

