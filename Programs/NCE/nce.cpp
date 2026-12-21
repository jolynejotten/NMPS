#include <iostream>
#include <string>
#include <filesystem>
#include <cmath>
#include <cstdlib>
#include <cstring>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using namespace std;
namespace fs = std::filesystem;

#include "Shared/nymera_lib.h"
#include "Shared/window.cpp"
#include "Shared/ticker.cpp"
#include "Shared/sound.cpp"

bool soundKick = false;
bool soundBuzz = false;

int main(){
    if (!platform_create_window(1200, 720, "NCE")) return 1;

    platform_add_button("Kick", 20, 20, 160, 30, [] { soundKick = !soundKick; });
    platform_add_button("Buzz", 20, 60, 160, 30, [] { soundBuzz = !soundBuzz; });

    Ticker kickTick{0.08f};

    while (platform_is_running()) {
        platform_update_window();

        if(kickTick.tick()){
            if(soundKick) sound_play(sound_kick());
            if(soundBuzz) sound_play(sound_buzz());
        }
    }

    return 0;
}
