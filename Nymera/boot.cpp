#include <iostream>
#include <string>
#include <filesystem>
#include <windows.h>
#include <vector>

namespace fs = std::filesystem;

// --- Internal Helper Functions ---

fs::path exeFolder() {
    char buf[MAX_PATH];
    GetModuleFileNameA(NULL, buf, MAX_PATH);
    return fs::path(buf).parent_path();
}

fs::path findFile(const std::string& folderName, const std::string& fileName) {
    fs::path p = exeFolder() / "Programs" / folderName / fileName;
    if (fs::exists(p)) return p;
    return fs::path();
}

int run_cmd(const std::string& c) {
    std::string full = "cmd.exe /c " + c;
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

bool BuildProgram(const fs::path& cpp) {
    fs::path exe = cpp;
    exe.replace_extension(".exe");

    // Kill the old instance before building
    std::string kill = "taskkill /F /IM \"" + exe.filename().string() + "\" >nul 2>&1";
    run_cmd(kill);

    std::string cmd = "g++ -g -std=gnu++17 \"" + cpp.string() +
                 "\" -I \"" + exeFolder().string() +
                 "\" -o \"" + exe.string() +
                 "\" -luser32 -lgdi32 -lwinmm -mwindows";

    return run_cmd(cmd) == 0;
}

void RunProgram(const fs::path& cpp) {
    fs::path exe = cpp;
    exe.replace_extension(".exe");
    std::string cmd = "start \"\" \"" + exe.string() + "\"";
    run_cmd(cmd);
}

// --- Public Logic for nmps.cpp ---

// These variables are shared by nmps.cpp and boot.cpp
fs::path address_nsc; 
fs::path address_nce; 
fs::path address_nxa; 

void BootPrograms() {
    address_nsc = findFile("NSC", "nsc.cpp");
    if (!address_nsc.empty()) std::cout << "NSC - Booted" << std::endl;
    else  std::cout << "NSC - Not Found" << std::endl;

    address_nce = findFile("NCE", "nce.cpp");
    if(!address_nce.empty()) std::cout << "NCE - Booted" << std::endl;
    else  std::cout << "NCE - Not Found" << std::endl;

    address_nxa = findFile("NXA", "nxa.cpp");
    if(!address_nxa.empty()) std::cout << "NXA - Booted" << std::endl;
    else  std::cout << "NXA - Not Found" << std::endl;
}

void LaunchProgram(const fs::path& address) {
    if (address.empty()) { 
        std::cout << "Not found." << std::endl;
        return;
    }

    std::cout << "Building..." << std::endl;

    if (BuildProgram(address)) { 
        RunProgram(address); 
    }
    else { 
        std::cout << "Build failed." << std::endl; 
    }
}

// --- The Reboot Sequence ---

void reboot() {
    std::cout << "Initiating system reboot..." << std::endl;

    // Get the source paths
    fs::path path_nsc = findFile("NSC", "nsc.cpp");
    fs::path path_nce = findFile("NCE", "nce.cpp");
    fs::path path_nxa = findFile("NXA", "nxa.cpp");
    fs::path main_cpp = exeFolder() / "nmps.cpp";

    // Construct a chained command string. 
    // This allows cmd.exe to handle the sequence even after the C++ program dies.
    // Using '&' allows cmd.exe to execute the sequence even after the C++ app exits.
    
    std::string cmd = "taskkill /F /IM \"nsc.exe\" >nul 2>&1 & ";
    cmd += "taskkill /F /IM \"nce.exe\" >nul 2>&1 & ";
    cmd += "taskkill /F /IM \"nxa.exe\" >nul 2>&1 & ";
    cmd += "taskkill /F /IM \"nmps.exe\" >nul 2>&1 & ";
    
    // Build the main program
    // Note: .string() is called on the path object only. 
    // The result of + ".exe" is already a std::string.
    cmd += "g++ -g -std=gnu++17 \"" + main_cpp.string() + 
            "\" -I \"" + exeFolder().string() + 
            "\" -o \"" + (main_cpp.string() + ".exe") + 
            "\" -luser32 -lgdi32 -lwinmm -mwindows & ";
            
    // Start the new program
    cmd += "start \"\" \"" + (main_cpp.string() + ".exe") + "\"";

    // Execute the chain and exit
    run_cmd(cmd);
    exit(0);
}

