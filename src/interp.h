// Records a level's drawing calls so that the iOS app can draw frames
// between ticks. ios/interp.cpp explains how. On other platforms the macros
// do nothing.

#ifndef INTERP_H
#define INTERP_H

#include "SDL.h"

// Defines __IPHONEOS__ on iOS.
#include "SDL_platform.h"

#ifdef __IPHONEOS__

// Whether drawing calls are being recorded.
extern bool interp_recording;

// Saves the background and starts recording. Call it in a level, after
// drawing the background and before drawing anything over it.
void interp_begin(void);

// Stops recording and works out how far each call's position moved since the
// tick before. Call it after the tick's last drawing call.
void interp_end(void);

// Sets the game object that the next drawing calls draw, so that interp_end
// can pair each call with the call that drew the same object the tick before.
// Pass NULL before calls that draw something other than a game object.
// In-between frames repeat those calls where the tick drew them. `ground` is
// true when the object moves with the scrolling background.
void interp_key(const void *object, bool ground);

// Sets the game object as interp_key does, for an object that is attached to
// the player's ship, such as a beam. In-between frames move that object as far
// as they move the ship.
void interp_ship_key(const void *object);

// Returns the object that interp_key last set.
const void *interp_object(void);

// Each of these records one call of the engine function that it is named
// after.
void interp_sprite(char *pic, int x, int y);
void interp_shade(int opt, char *pic, int x, int y);
void interp_line(int x, int y, int x2, int y2, int color);
void interp_shadow(char *pic, int x, int y);
void interp_flame(bool up, int x, int y, int width, int frame);

// Shows a frame at each display refresh until the 70 Hz counter reaches
// `end_count`, the count at which the tick ends. Returns whether it showed a
// frame. It returns false when the display isn't refreshing, and the caller
// then shows the tick's frame.
bool interp_show(int end_count);

// Returns a texture that holds the tall frame, to draw in place of the
// engine's picture, or NULL when the picture isn't an in-between frame.
// `screen` holds the picture, and `upscaled` is the texture that the caller
// draws the result into.
SDL_Texture *interp_tall_texture(SDL_Renderer *renderer, const SDL_Surface *screen, SDL_Texture *upscaled);

#define INTERP_KEY(object, ground) interp_key(object, ground)
#define INTERP_SHIP_KEY(object) interp_ship_key(object)
#define INTERP_OBJECT() interp_object()
#define INTERP_RECORD(call) \
	do \
	{ \
		if (interp_recording) \
			call; \
	} while (0)

#else

#define INTERP_KEY(object, ground) ((void)0)
#define INTERP_SHIP_KEY(object) ((void)0)
#define INTERP_OBJECT() NULL
#define INTERP_RECORD(call) ((void)0)

#endif //__IPHONEOS__

#endif // INTERP_H
