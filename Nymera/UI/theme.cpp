#pragma once

static HWND window = NULL;

// Theme
static bool g_dark = false;
static COLORREF g_bgColor = RGB(240, 240, 240);
static HBRUSH g_bgBrush = NULL;            // background brush for texts and text boxes

// C:\Users\<you>\AppData\Roaming\NMPS\settings.ini
static bool theme_settings_path(char* out, size_t size){
    char dir[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("APPDATA", dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return false;

    snprintf(out, size, "%s\\NMPS", dir);
    CreateDirectoryA(out, NULL);               // fine if it already exists
    snprintf(out, size, "%s\\NMPS\\settings.ini", dir);
    return true;
}

static void theme_save(){
    char path[MAX_PATH];
    if (theme_settings_path(path, sizeof(path)))
        WritePrivateProfileStringA("Window", "DarkMode", g_dark ? "1" : "0", path);
}

static bool theme_load(){
    char path[MAX_PATH];
    if (!theme_settings_path(path, sizeof(path))) return false;
    return GetPrivateProfileIntA("Window", "DarkMode", 0, path) != 0;
}

void platform_set_dark_mode(bool dark, bool save = true){
    g_dark = dark;
    g_bgColor = dark ? RGB(30, 30, 30) : RGB(240, 240, 240);

    if (g_bgBrush) DeleteObject(g_bgBrush);
    g_bgBrush = CreateSolidBrush(g_bgColor);

    if (save) theme_save();
    if (!window) return;

    // Dark title bar (Windows 10 2004 and newer)
    typedef HRESULT (WINAPI *DwmSetAttrFn)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    if (dwm) {
        DwmSetAttrFn fn = (DwmSetAttrFn)GetProcAddress(dwm, "DwmSetWindowAttribute");
        if (fn) {
            BOOL v = dark ? TRUE : FALSE;
            fn(window, 20, &v, sizeof(v));
        }
        FreeLibrary(dwm);
    }

    RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

// Saves the new choice
void platform_toggle_theme(){ platform_set_dark_mode(!g_dark); }

bool platform_is_dark_mode(){ return g_dark; }
