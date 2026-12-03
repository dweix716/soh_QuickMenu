#ifdef __APPLE__
#include <SDL_gamecontroller.h>
#include <SDL_timer.h>
#else
#include <SDL2/SDL_gamecontroller.h>
#include <SDL2/SDL_timer.h>
#endif
extern "C" int QuickMenu_R3Down(void) {
    // Use existing SDL handles only; do not open or take ownership of devices.
    for(int i=0;i<SDL_NumJoysticks();i++) {
        SDL_GameController* c=SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i));
        if(c && SDL_GameControllerGetAttached(c)) return SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_RIGHTSTICK)!=0;
    }
    return 0;
}

extern "C" uint32_t QuickMenu_NowMs(void) { return SDL_GetTicks(); }
