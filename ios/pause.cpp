// Stops a level while the app is out of the foreground, and counts down from
// 3 before the level goes on.

#include "ios.h"

#include "demo.h"
#include "i_video.h"
#include "rap.h"

// Returns whether the player is steering the ship in a level. input.cpp
// defines it.
bool IPT_MouseGrab(void);

// Whether the app is in the foreground and receives touches.
static bool active = true;

// Whether the level has to count down before its next tick.
static bool requested = false;

// The digit that the countdown shows, or 0 outside a countdown.
static int digit = 0;

// How long the countdown shows each digit, in milliseconds.
static const Uint32 digit_time = 700;

// SDL calls this as soon as iOS reports that the app left the foreground or
// returned to it. iOS can suspend the app before the engine next reads
// events, so this function saves the pilot.
static int SDLCALL watch(void *userdata, SDL_Event *event)
{
	(void)userdata;

	if (event->type == SDL_APP_WILLENTERBACKGROUND)
	{
		active = false;

		if (IPT_MouseGrab() && demo_mode != DEMO_PLAYBACK)
			requested = true;

		ios_save_resume();
	}
	else if (event->type == SDL_APP_DIDENTERFOREGROUND)
	{
		active = true;

		// Another device may have saved a pilot while this app was in the
		// background.
		ios_saves_sync();
	}

	return 0;
}

void ios_watch_app(void)
{
	SDL_AddEventWatch(watch, NULL);
}

void ios_request_countdown(void)
{
	requested = true;
}

bool ios_countdown(void)
{
	if (!requested)
		return false;

	Uint32 start = SDL_GetTicks();

	for (;;)
	{
		I_GetEvent();

		// Start again from 3 while the app is out of the foreground, and
		// when it leaves the foreground during the countdown.
		if (requested || !active)
		{
			requested = false;
			start = SDL_GetTicks();
		}

		const Uint32 elapsed = SDL_GetTicks() - start;

		if (elapsed >= 3 * digit_time)
			break;

		digit = 3 - elapsed / digit_time;

		// iOS doesn't let an app draw in the background.
		if (active)
			I_FinishUpdate();

		SDL_Delay(8);
	}

	digit = 0;

	return true;
}

int ios_countdown_digit(void)
{
	return digit;
}
