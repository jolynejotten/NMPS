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
#include "Shared/ticker.cpp"
#include "Shared/sound.cpp"

int main()
{
    if (!platform_create_window(1200, 720, "NCE")) return 1;

    Ticker kickTick{0.08f};

    while (platform_is_running()) {
        platform_update_window();

        if(kickTick.tick()){
            sound_play(sound_kick());
        }
    }

    return 0;
}
