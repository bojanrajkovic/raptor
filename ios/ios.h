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

// Where the game's picture and the unsafe strips are on the screen, in
// pixels.
typedef struct
{
	SDL_FRect picture;

	// The widths of the strips at the screen's left and right sides that
	// iOS marks as unsafe, such as the strip that holds a camera cutout.
	float left_inset, right_inset;
} IosLayout;

// Prepares the renderer for a frame, and returns where the picture is. Call
// it before drawing each frame.
//
// It sets the renderer's scale to the scale of the screen that's on, so
// that the app draws at that screen's resolution after iPhone Duo folds or
// unfolds. It also moves the picture off center where the picture would
// otherwise lie under a camera cutout. layout.h describes where it goes.
IosLayout ios_place_picture(SDL_Window *window);

// Shows the screen keyboard. `bottom` is the lower edge of the text being
// typed, as a fraction of the window's height. SDL moves the picture up far
// enough to keep that edge above the keyboard. SDL_StopTextInput hides the
// keyboard.
void ios_show_keyboard(float bottom);

// Moves the pointer to a finger's position, and presses the mouse button when
// that finger lifts. `type` is SDL_FINGERDOWN, SDL_FINGERMOTION, or
// SDL_FINGERUP. `x` and `y` are the finger's position in the game's 320x200
// picture. They're outside the picture's bounds when the finger is outside
// the picture.
void ios_touch(Uint32 type, SDL_FingerID id, float x, float y);

// Releases the mouse button when a click ends. Call it each time the engine
// reads its events.
void ios_touch_update(void);

// Reads and sets the pointer's position in the game's 320x200 picture. The
// engine's mouse code calls these in place of SDL's mouse functions.
void ios_touch_pointer(int *x, int *y);
void ios_touch_set_pointer(int x, int y);

// Presses or releases a button for a finger event, and returns whether a
// button handled the event. `x` and `y` are the finger's position as SDL
// reports it, in fractions of the picture's width and height. When this
// returns false, pass the event to ios_touch.
bool ios_buttons_touch(Uint32 type, SDL_FingerID id, float x, float y);

// Releases each button once its finger has lifted. Call it each time the
// engine reads its events.
void ios_buttons_update(void);

// Draws the buttons while the player flies the ship. Call it after the
// game's picture is drawn and before SDL_RenderPresent. `layout` is what
// ios_place_picture returned for this frame.
void ios_buttons_draw(SDL_Renderer *renderer, const IosLayout *layout);

#ifdef __cplusplus
}
#endif

#endif // IOS_H
