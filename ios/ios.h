// Declares the functions that the engine calls in an iOS build.

#ifndef IOS_H
#define IOS_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

// Attaches the window to the app's scene. Call it after SDL_CreateWindow and
// before SDL shows the window.
void ios_init_window(SDL_Window *window);

#ifdef __cplusplus
}
#endif

#endif // IOS_H
