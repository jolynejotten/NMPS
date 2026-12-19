#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vector>
#include <functional>

// ###
// Platform Globals
// ###
static bool running = true;
static HWND window = NULL;

// Buttons created by the program. Button id = BUTTON_ID_BASE + index.
static const int BUTTON_ID_BASE = 1000;
static std::vector<std::function<void()>> g_buttonCallbacks;

// Old single-button API, kept so older programs keep working
static void (*g_buttonCallback)() = nullptr;

void platform_set_button_callback(void (*callback)())
{
    g_buttonCallback = callback;
}

// ###
// Add a button (call after platform_create_window)
//   onClick runs when the button is clicked, it can be a function or a lambda
// ###
int platform_add_button(const char* label, int x, int y, int w, int h,
                        std::function<void()> onClick)
{
    if (!window) return -1;

    int index = (int)g_buttonCallbacks.size();
    g_buttonCallbacks.push_back(onClick);

    CreateWindowA(
        "BUTTON", label,
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h,
        window,
        (HMENU)(INT_PTR)(BUTTON_ID_BASE + index),
        GetModuleHandleA(0),
        NULL
    );

    return index;
}

// ###
// Windows Platform
// ###
LRESULT CALLBACK windows_window_callback(
    HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {

        case WM_COMMAND: {
            int index = (int)LOWORD(wParam) - BUTTON_ID_BASE;

            if (HIWORD(wParam) == BN_CLICKED &&
                index >= 0 && index < (int)g_buttonCallbacks.size()) {
                if (g_buttonCallbacks[index]) {
                    g_buttonCallbacks[index]();
                }
            }
            return 0;
        }

        case WM_CLOSE: {
            DestroyWindow(hwnd);
            return 0;
        }

        case WM_DESTROY: {
            running = false;
            PostQuitMessage(0);
            return 0;
        }

        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

// ###
// Create Window
// ###
bool platform_create_window(int width, int height, const char* title)
{
    HINSTANCE instance = GetModuleHandleA(0);

    WNDCLASSA wc = {};
    wc.hInstance = instance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = title;
    wc.lpfnWndProc = windows_window_callback;

    if (!RegisterClassA(&wc)) return false;

    window = CreateWindowExA(
        0,
        title,
        title,
        WS_OVERLAPPEDWINDOW,
        100, 100,
        width, height,
        NULL, NULL,
        instance,
        NULL
    );

    if (window == NULL)
        return false;

    ShowWindow(window, SW_SHOW);

    // Older programs: if they set the single callback, give them their "Click me" button
    if (g_buttonCallback) {
        platform_add_button("Click me", 20, 20, 120, 30, g_buttonCallback);
    }

    return true;
}

// ###
// Update Window
// ###
void platform_update_window()
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            running = false;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    Sleep(1); // don't burn a full CPU core
}

bool platform_is_running()
{
    return running;
}
