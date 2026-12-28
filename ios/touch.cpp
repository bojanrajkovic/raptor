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
// Outside a level, the pointer follows a finger while the finger is down, and
// this file clicks the mouse button when the finger lifts. The hangar shows
// the name of the room under the pointer, and the game enters that room as
// soon as the button goes down. With a click on lift, the player can slide a
// finger from room to room and read each name before entering a room.
//
// In a level, the ship flies to the pointer. A drag moves the pointer by the
// distance that the finger moves, so the finger doesn't have to cover the
// ship. While the finger is down, this file holds the mouse button down, and
// the guns fire.

#include "ios.h"

#include "gfxapi.h"
#include "ptrapi.h"
#include "rap.h"

// Returns whether the player is steering the ship in a level. input.cpp
// defines it.
bool IPT_MouseGrab(void);

// The pointer's position in the game's 320x200 picture.
static float pointer_x = SCREENWIDTH / 2, pointer_y = SCREENHEIGHT / 2;

// The finger that moves the pointer. ios_touch ignores other fingers while
// it's down.
static bool finger_down = false;
static SDL_FingerID finger;

// Whether that finger went down in a level, where it steers the ship.
static bool steering = false;

// Where the steering finger was at its last event.
static float last_x, last_y;

// A click holds the button down for this long, in milliseconds. The menus
// read the button about every 14 ms, so a click spans several reads.
static const Uint32 click_length = 80;

// The SDL_GetTicks time at which ios_touch_update releases the button, or 0
// when no click is in progress.
static Uint32 click_end = 0;

static float clamp(float value, float min, float max)
{
	return value < min ? min : value > max ? max : value;
}

static void move_pointer(float x, float y)
{
	pointer_x = clamp(x, 0, SCREENWIDTH - 1);
	pointer_y = clamp(y, 0, SCREENHEIGHT - 1);
}

// Moves the pointer by the distance that the steering finger has moved since
// its last event. steer clamps the pointer to the area that the ship's center
// can reach. So after a drag past an edge, the ship moves as soon as the
// finger turns back.
static void steer(float x, float y)
{
	pointer_x = clamp(pointer_x + x - last_x, PLAYERMINX + PLAYERWIDTH / 2, PLAYERMAXX - PLAYERWIDTH / 2);
	pointer_y = clamp(pointer_y + y - last_y, MINPLAYERY + PLAYERHEIGHT / 2, MAXPLAYERY + PLAYERHEIGHT / 2);
	last_x = x;
	last_y = y;
}

void ios_touch(Uint32 type, SDL_FingerID id, float x, float y)
{
#ifdef __TVOS__
	// On tvOS every finger event is a touch on the Siri Remote, and SDL
	// reports each touch as starting at the center of the screen. In a level
	// the touch steers the ship, and steering uses only the distance that
	// the finger moves. A touch that starts outside a level would move the
	// pointer to the center of the screen and click there, so ignore it. The
	// menus still work, because SDL also sends the remote's swipes and
	// clicks as key events.
	if (type == SDL_FINGERDOWN && !IPT_MouseGrab())
		return;
#endif

	switch (type)
	{
	case SDL_FINGERDOWN:
		if (finger_down)
			break;

		finger_down = true;
		finger = id;
		ios_use_controller(false);
		steering = IPT_MouseGrab();

		if (steering)
		{
			// Start the drag from the ship, so that the ship stays where it
			// is until the finger moves.
			pointer_x = playerx + PLAYERWIDTH / 2;
			pointer_y = playery + PLAYERHEIGHT / 2;
			last_x = x;
			last_y = y;

			// In touch mode, the engine maps the first mouse button to the
			// guns, whatever the settings file maps that button to.
			touchmode = 1;
			mouseb1 = 1;
			mouse_b1_ack = 1;
			click_end = 0;
		}
		else
		{
			move_pointer(x, y);
		}
		break;

	case SDL_FINGERMOTION:
		if (!finger_down || id != finger)
			break;

		if (steering)
			steer(x, y);
		else
			move_pointer(x, y);
		break;

	case SDL_FINGERUP:
		if (!finger_down || id != finger)
			break;

		finger_down = false;

		if (steering)
		{
			steer(x, y);
			mouseb1 = 0;
		}
		else
		{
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

	// If the level ends or a dialog opens while the steering finger is down,
	// release the button and ignore the rest of that touch, so that lifting
	// the finger doesn't click.
	if (finger_down && steering && !IPT_MouseGrab())
	{
		finger_down = false;
		mouseb1 = 0;
	}
}

void ios_touch_pointer(int *x, int *y)
{
	*x = (int)pointer_x;
	*y = (int)pointer_y;
}

void ios_touch_set_pointer(int x, int y)
{
	pointer_x = x;
	pointer_y = y;
}
