#include <iostream>
#include <string>
#include <filesystem>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using namespace std;
namespace fs = std::filesystem;

#include "Shared/nymera_lib.h"
#include "Shared/window.cpp"
#include "Shared/sound.cpp"
#include "Shared/ticker.cpp"

// ###
// Program Manager Declarations
// ###
fs::path exeFolder();
fs::path findFile(const string& folderName, const string& fileName);

void BootPrograms();

bool BuildProgram(const fs::path& cpp);
void RunProgram(const fs::path& cpp);
void LaunchProgram(const fs::path& address);


fs::path address_nsc; // Nymera Smart Connections
fs::path address_nce; // Nymera Car Engine
fs::path address_nxa; // Nymera Xeno Archive

// Locate NMPS executable folder
fs::path exeFolder(){
    char buf[MAX_PATH];

    GetModuleFileNameA(NULL, buf, MAX_PATH);

    return fs::path(buf).parent_path();
}

// Locate a specific program
fs::path findFile(const string& folderName, const string& fileName){
    fs::path p = exeFolder() / "Programs" / folderName / fileName;

    if (fs::exists(p)) return p;

    return fs::path();
}

// Find available programs
void BootPrograms(){
    address_nsc = findFile("NSC", "nsc.cpp");
    if (!address_nsc.empty()) cout << "NSC - Booted" << endl;
    else  cout << "NSC - Not Found" << endl;

    address_nce = findFile("NCE", "nce.cpp");
    if(!address_nce.empty()) cout << "NCE - Booted" << endl;
    else  cout << "NCE - Not Found" << endl;
}

bool showConsole = false;

// Runs a command. Hidden when showConsole is false.
int run_cmd(const string& c){
    if (showConsole) return system(c.c_str());

    string full = "cmd.exe /c " + c;
    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};

    if (!CreateProcessA(NULL, full.data(), NULL, NULL, FALSE,
                         CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
        return -1;

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}

// Build program
bool BuildProgram(const fs::path& cpp){
    fs::path exe = cpp;
    exe.replace_extension(".exe");

    // Close the old instance
    string kill = "taskkill /F /IM \"" + exe.filename().string() + "\" >nul 2>&1";
    run_cmd(kill);

    // -I lets programs write #include "Shared/window.cpp"
    string cmd = "g++ -g -std=gnu++17 \"" + cpp.string() +
                 "\" -I \"" + exeFolder().string() +
                 "\" -o \"" + exe.string() +
                 "\" -luser32 -lgdi32 -lwinmm";
    if(!showConsole) cmd += " -mwindows";

    return run_cmd(cmd) == 0;
}

void RunProgram(const fs::path& cpp){
    fs::path exe = cpp;
    exe.replace_extension(".exe");

    string cmd = "start \"\" \"" + exe.string() + "\"";

    run_cmd(cmd);
}

void LaunchProgram(const fs::path& address){
    if (address.empty()) { 
        cout << "Not found." << endl;
        return;
    }

    cout << "Building..." << endl;

    if (BuildProgram(address)) { RunProgram(address); }
    else { cout << "Build failed." << endl; }
}

void launch_nsc_button(){
    LaunchProgram(address_nsc);
    SM_TRACE("NSC - Launched");
    sound_play(sound_blip());
}

void launch_nce_button(){
    LaunchProgram(address_nce);
    SM_TRACE("NCE - LAUNCHED");
    sound_play(sound_blip());
}

void launch_nxa_button(){
    LaunchProgram(address_nxa);
    SM_TRACE("NXA - LAUNCHED");
    sound_play(sound_blip());
}

int main(){
    if (!platform_create_window(1200, 720, "NMPS")) return 1;

    platform_add_button("Launch NSC", 20, 20, 160, 30, launch_nsc_button);
    platform_add_button("Launch NCE", 20, 60, 160, 30, launch_nce_button);
    platform_add_button("Launch NXA", 20, 100, 160, 30, launch_nxa_button); 

    BootPrograms();
    
    platform_add_button("Theme", 20, 100, 160, 30, platform_toggle_theme);

    while (platform_is_running()) {
        platform_update_window();
    }

    return 0;
}
