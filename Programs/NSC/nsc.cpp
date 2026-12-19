//obsClient_.SetCurrent ProgramScene("Gaming")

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

int main()
{
    if (!platform_create_window(1200, 720, "NSC")) return 1;

    while (platform_is_running()) {
        platform_update_window();
    }

    return 0;
}
