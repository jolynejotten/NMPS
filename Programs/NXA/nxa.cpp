#include "Nymera\nymera.h"


int main(){
    if (!platform_create_window(1200, 720, "NXA")) return 1;

   
    while (platform_is_running()) {
        platform_update_window();
    }

    return 0;
}

