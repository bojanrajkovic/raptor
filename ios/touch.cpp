// Converts touches to the pointer position and the mouse button state that
// the engine's mouse code reads.
//
// SDL can report a touch as mouse events. The engine keeps the mouse in
// relative mode and also sets the mouse's position itself. In relative mode,
// SDL adds each touch's distance from the previous touch to the mouse's
// position, so the position is wrong after the engine has set it. So the app
// turns off SDL's mouse events for touches, and this file stores the
// pointer's position.
//
// The pointer follows a finger while the finger is down, and this file clicks
// the mouse button when the finger lifts. The hangar shows the name of the
// room under the pointer, and the game enters that room as soon as the button
// goes down. With a click on lift, the player can slide a finger from room to
// room and read each name before entering a room.

#include "ios.h"

#include "gfxapi.h"
#include "ptrapi.h"

// The pointer's position in the game's 320x200 picture.
static int pointer_x = SCREENWIDTH / 2, pointer_y = SCREENHEIGHT / 2;

// The finger that moves the pointer. ios_touch ignores other fingers while
// it's down.
static bool finger_down = false;
static SDL_FingerID finger;

// A click holds the button down for this long, in milliseconds. The menus
// read the button about every 14 ms, so a click spans several reads.
static const Uint32 click_length = 80;

// The SDL_GetTicks time at which ios_touch_update releases the button, or 0
// when no click is in progress.
static Uint32 click_end = 0;

static void move_pointer(float x, float y)
{
	pointer_x = x < 0 ? 0 : x > SCREENWIDTH - 1 ? SCREENWIDTH - 1 : (int)x;
	pointer_y = y < 0 ? 0 : y > SCREENHEIGHT - 1 ? SCREENHEIGHT - 1 : (int)y;
}

void ios_touch(Uint32 type, SDL_FingerID id, float x, float y)
{
	switch (type)
	{
	case SDL_FINGERDOWN:
		if (finger_down)
			break;

		finger_down = true;
		finger = id;
		move_pointer(x, y);
		break;

	case SDL_FINGERMOTION:
		if (finger_down && id == finger)
			move_pointer(x, y);
		break;

	case SDL_FINGERUP:
		if (finger_down && id == finger)
		{
			finger_down = false;
			move_pointer(x, y);

			mouseb1 = 1;
			mouse_b1_ack = 1;
			click_end = SDL_GetTicks() + click_length;
		}
		break;
	}
}

void ios_touch_update(void)
{
	if (click_end != 0 && SDL_TICKS_PASSED(SDL_GetTicks(), click_end))
	{
		mouseb1 = 0;
		click_end = 0;
	}
}

void ios_touch_pointer(int *x, int *y)
{
	*x = pointer_x;
	*y = pointer_y;
}

void ios_touch_set_pointer(int x, int y)
{
	pointer_x = x;
	pointer_y = y;
}
