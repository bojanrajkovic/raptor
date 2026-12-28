// Chooses whether a game controller or the finger steers the ship.
//
// The engine steers the ship with one kind of control, which it reads from
// the settings file at launch. The app has no settings screen, so it sets
// the control to whichever the player used last, the controller or the
// finger.

#include "ios.h"

#include <stdlib.h>

#include "input.h"

// swdapi.cpp defines this flag. When it's set, a menu highlights the item
// that the arrow keys move from. In a menu, a controller's direction pad and
// the Siri Remote both send arrow keys.
extern int usekb_flag;

// A stick at rest reports small movements. The engine ignores movements up
// to this size, out of 32767.
static const int dead_zone = 8000;

void ios_use_controller(bool controller)
{
	control = controller ? I_JOYSTICK : I_MOUSE;
#ifdef __TVOS__
	usekb_flag = true;
#else
	usekb_flag = controller;
#endif
}

void ios_controller_event(const SDL_Event *event)
{
	if (event->type == SDL_CONTROLLERBUTTONDOWN ||
	    (event->type == SDL_CONTROLLERAXISMOTION && abs(event->caxis.value) > dead_zone))
	{
		ios_use_controller(true);
	}
}
