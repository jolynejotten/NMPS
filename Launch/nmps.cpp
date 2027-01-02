#include "../Nymera\nymera.h"
#include "boot.cpp"

bool showConsole = false;

int main(){
    if (!platform_create_window(1200, 720, "NMPS")) return 1;

    // Buttons
    platform_add_button("Launch NSC", 20, 20, 160, 30,[] { LaunchProgram(address_nsc); });
    platform_add_button("Launch NCE", 20, 60, 160, 30, [] { LaunchProgram(address_nce); });
    platform_add_button("Launch NXA", 20, 100, 160, 30, [] { LaunchProgram(address_nxa); }); 
    
    BootPrograms(); 
    
    platform_add_button("Theme", 20, 140, 160, 30, platform_toggle_theme);

    // Reboot Button
    platform_add_button("REBOOT", 20, 180, 160, 30, [] { reboot(); });

    while (platform_is_running()) {
        platform_update_window();
    }

    return 0;
}
