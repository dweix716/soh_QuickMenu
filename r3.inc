#ifdef __APPLE__
#include <SDL_timer.h>
#else
#include <SDL2/SDL_timer.h>
#endif
extern "C" uint32_t QuickMenu_NowMs(void) { return SDL_GetTicks(); }
