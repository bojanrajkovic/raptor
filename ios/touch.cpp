// Turns touches into the pointer and the mouse button that the engine's mouse
// code reads.
//
// SDL can report a touch as mouse events. The engine keeps the mouse in
// relative mode and also sets the mouse's position itself. In relative mode,
// SDL adds each touch's distance from the previous touch to the mouse's
// position, so the position is wrong after the engine has set it. The app
// therefore turns SDL's mouse events for touches off, and this file keeps
// the pointer's position.
//
// The pointer follows a finger while the finger is down, and the button
// clicks when the finger lifts. The hangar names the room under the pointer,
// so a finger can slide to a room's name before it lifts to enter the room.

#include "ios.h"

#include "gfxapi.h"
#include "ptrapi.h"

// The pointer's position in the game's 320x200 picture.
static int pointer_x = SCREENWIDTH / 2, pointer_y = SCREENHEIGHT / 2;

// The finger that moves the pointer. Other fingers are ignored while it's
// down.
static bool finger_down = false;
static SDL_FingerID finger;

// A click holds the button down for this long, in milliseconds. The menus
// read the button about every 14 ms.
static const Uint32 click_length = 80;

// When the current click's button comes up, as an SDL_GetTicks time, or 0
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
