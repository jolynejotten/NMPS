#include "ui_manager.h"
#include "theme.cpp"

// ###
// Platform Globals
// ###
static bool running = true;

// Buttons created by the program. Button id = BUTTON_ID_BASE + index.
static const int BUTTON_ID_BASE = 1000;
static std::vector<Fn> g_buttonCallbacks;

// Old single-button API, kept so older programs keep working
static void (*g_buttonCallback)() = nullptr;

void platform_set_button_callback(void (*callback)()){ g_buttonCallback = callback; }

// Layout: every item remembers its fractions and is moved when the window resizes
struct Placed { HWND hwnd; float x, y, w, h; };

// Everything currently on screen (buttons, texts, text boxes)
static std::vector<Placed> g_items;

// Put one item at its place in the current window size
static void layout_item(const Placed& p){
    RECT r;
    GetClientRect(window, &r);
    MoveWindow(p.hwnd,
               (int)(p.x * r.right), (int)(p.y * r.bottom),
               (int)(p.w * r.right), (int)(p.h * r.bottom), TRUE);
}

static void layout_all(){ for (const Placed& p : g_items) layout_item(p); }

int platform_add_button(const char* label, int x, int y, int w, int h, Fn onClick){
    if (!window) return -1;

    int index = (int)g_buttonCallbacks.size();
    g_buttonCallbacks.push_back(onClick);

    HWND btn = CreateWindowA(
        "BUTTON", label,
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h,
        window,
        (HMENU)(INT_PTR)(BUTTON_ID_BASE + index),
        GetModuleHandleA(0),
        NULL
    );

    if (btn) {
        RECT r;
        GetClientRect(window, &r);
        if (r.right > 0 && r.bottom > 0) {
            // tracked, so a page switch removes it and a resize moves it
            g_items.push_back({ btn, (float)x / r.right, (float)y / r.bottom,
                                     (float)w / r.right, (float)h / r.bottom });
        }
    }

    return index;
}

// Pages
void platform_clear_page(){
    for (const Placed& p : g_items) DestroyWindow(p.hwnd);
    g_items.clear();
    g_buttonCallbacks.clear();
}

int platform_item_count(){ return (int)g_items.size(); }

// Text typed into the item at this position in the page (0 = the first item)
std::string platform_get_text(int i){
    if (i < 0 || i >= (int)g_items.size()) return "";

    int len = GetWindowTextLengthA(g_items[i].hwnd);
    std::string s(len, '\0');
    GetWindowTextA(g_items[i].hwnd, s.data(), len + 1);
    return s;
}

void platform_clear_text(int i) {
    if (i < 0 || i >= (int)g_items.size()) return;

    SetWindowTextA(g_items[i].hwnd, "");
}

void platform_switch_page(const Page& page){
    if (!window) return;

    platform_clear_page();

    for (const Item& it : page) {
        HWND h = NULL;

        // position and size are 0 here, layout_item sets them from the fractions
        switch (it.type) {
            case Item::Type::Button: {
                int index = (int)g_buttonCallbacks.size();
                g_buttonCallbacks.push_back(it.onClick);

                h = CreateWindowA(
                    "BUTTON", it.text.c_str(),
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    0, 0, 0, 0,
                    window, (HMENU)(INT_PTR)(BUTTON_ID_BASE + index),
                    GetModuleHandleA(0), NULL);
                break;
            }

            case Item::Type::Text: {
                h = CreateWindowA(
                    "STATIC", it.text.c_str(),
                    WS_CHILD | WS_VISIBLE,
                    0, 0, 0, 0,
                    window, NULL, GetModuleHandleA(0), NULL);
                break;
            }

            case Item::Type::TextBox: {
                h = CreateWindowA(
                    "EDIT", it.text.c_str(),
                    WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
                    ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                    0, 0, 0, 0,
                    window, NULL, GetModuleHandleA(0), NULL);
                break;
            }
            case Item::Type::Input: {
                h = CreateWindowA(
                    "EDIT", it.text.c_str(),
                    WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                    0, 0, 0, 0,
                    window, NULL, GetModuleHandleA(0), NULL);
                break;
            }

            case Item::Type::InputBox: {
                h = CreateWindowA(
                    "EDIT", it.text.c_str(),
                    WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
                    ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL,
                    0, 0, 0, 0,
                    window, NULL, GetModuleHandleA(0), NULL);
                break;
            }
        }

        if (h) {
            g_items.push_back({ h, it.x, it.y, it.w, it.h });
            layout_item(g_items.back());
        }
    }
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
                Fn fn = g_buttonCallbacks[index];   // copy: the click may switch the page
                if (fn) fn();
            }
            return 0;
        }

        // Snapping, stretching or maximizing: move every item to its new place
        case WM_SIZE: {
            if (wParam != SIZE_MINIMIZED) layout_all();
            return 0;
        }

        case WM_CLOSE: {
            DestroyWindow(hwnd);
            return 0;
        }

        case WM_ERASEBKGND: {
            HDC dc = (HDC)wParam;
            RECT r;
            GetClientRect(hwnd, &r);
            FillRect(dc, &r, g_bgBrush);
            return 1;
        }

        // Texts and text boxes follow the theme
        case WM_CTLCOLORSTATIC: {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, g_dark ? RGB(230, 230, 230) : RGB(0, 0, 0));
            SetBkColor(dc, g_bgColor);
            return (LRESULT)g_bgBrush;
        }
        case WM_CTLCOLOREDIT: {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, g_dark ? RGB(230, 230, 230) : RGB(0, 0, 0));
            SetBkColor(dc, g_bgColor);
            return (LRESULT)g_bgBrush;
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

bool platform_create_window(int width, int height, const char* title){
    HINSTANCE instance = GetModuleHandleA(0);

    WNDCLASSA wc = {};
    wc.style = CS_HREDRAW | CS_VREDRAW;      // repaint the background when resized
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

    platform_set_dark_mode(theme_load(), false); // restore the saved theme
    ShowWindow(window, SW_SHOW);

    // Older programs: if they set the single callback, give them their "Click me" button
    if (g_buttonCallback) {
        platform_add_button("Click me", 20, 20, 120, 30, g_buttonCallback);
    }

    return true;
}

void platform_update_window(){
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

bool platform_is_running(){ return running; }
