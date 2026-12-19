#include <iostream>
#include <string>
#include <filesystem>
#include <cstdlib>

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

// ###
// Program Globals
// ###
fs::path address_nsc; // Nymera Smart Connections
fs::path address_nce; // Nymera Car Engine

// ###
// Program Manager
// ###

// Locate NMPS executable folder
fs::path exeFolder()
{
    char buf[MAX_PATH];

    GetModuleFileNameA(NULL, buf, MAX_PATH);

    return fs::path(buf).parent_path();
}

// Locate a specific program
fs::path findFile(const string& folderName, const string& fileName)
{
    fs::path p = exeFolder() / "Programs" / folderName / fileName;

    if (fs::exists(p)) return p;

    return fs::path();
}

// Find available programs
void BootPrograms()
{
    address_nsc = findFile("NSC", "nsc.cpp");
    if (!address_nsc.empty()) cout << "NSC - Booted" << endl;
    else cout << "NSC - Not Found" << endl;

    address_nce = findFile("NCE", "nce.cpp");
    if(!address_nce.empty()) cout << "NCE - Booted" << endl;
    else cout << "NCE - Not Found" << endl;
}

// Build program
bool BuildProgram(const fs::path& cpp)
{
    fs::path exe = cpp;
    exe.replace_extension(".exe");

    // Close the old instance so the exe isn't locked
    string kill = "taskkill /F /IM \"" + exe.filename().string() + "\" >nul 2>&1";
    system(kill.c_str());

    // -I lets programs write #include "Shared/window.cpp"
    string cmd = "g++ -g -std=gnu++17 \"" + cpp.string() +
                 "\" -I \"" + exeFolder().string() +
                 "\" -o \"" + exe.string() +
                 "\" -luser32 -lgdi32 -lwinmm";

    return system(cmd.c_str()) == 0;
}

// Run program
void RunProgram(const fs::path& cpp)
{
    fs::path exe = cpp;
    exe.replace_extension(".exe");

    string cmd = "start \"\" \"" + exe.string() + "\"";

    system(cmd.c_str());
}

// Launch program
void LaunchProgram(const fs::path& address)
{
    if (address.empty()) { 
        cout << "Not found." << endl;
        return;
    }

    cout << "Building..." << endl;

    if (BuildProgram(address)) {
        RunProgram(address);
    }
    else {
        cout << "Build failed." << endl;
    }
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

// ###
// Main
// ###
int main()
{
    if (!platform_create_window(1200, 720, "NMPS")) return 1;

    platform_add_button("Launch NSC", 20, 20, 160, 30, launch_nsc_button);
    platform_add_button("Launch NCE", 20, 60, 160, 30, launch_nce_button);

    BootPrograms();

    while (platform_is_running()) {
        platform_update_window();
    }

    return 0;
}
