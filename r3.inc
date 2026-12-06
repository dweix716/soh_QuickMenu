#ifdef __APPLE__
#include <SDL_gamecontroller.h>
#include <SDL_timer.h>
#else
#include <SDL2/SDL_gamecontroller.h>
#include <SDL2/SDL_timer.h>
#endif
extern "C" int QuickMenu_ButtonDown(int key) {
    static const SDL_GameControllerButton buttons[]={SDL_CONTROLLER_BUTTON_RIGHTSTICK,SDL_CONTROLLER_BUTTON_LEFTSTICK,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_BACK,
        SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT};
    if(key<0 || key>=9)return 0;
    // Use existing SDL handles only; do not open or take ownership of devices.
    for(int i=0;i<SDL_NumJoysticks();i++) {
        SDL_GameController* c=SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i));
        if(c && SDL_GameControllerGetAttached(c)) return SDL_GameControllerGetButton(c,buttons[key])!=0;
    }
    return 0;
}

extern "C" int QuickMenu_R3Down(void){return QuickMenu_ButtonDown(0);}

extern "C" uint32_t QuickMenu_NowMs(void) { return SDL_GetTicks(); }
