// Returns the player to the game when the app starts again after iOS ended
// it during a game.
//
// The engine writes a pilot's file only when the player chooses Save Pilot.
// This code writes the pilot to a second file, RESUME.FIL, in the same
// format, and records the pilot's slot in SETUP.INI. It writes both when the
// app leaves the foreground outside a level, and when a level starts. During
// a level it leaves both unchanged, so the next launch loads the pilot as it
// was before the level. replay.cpp then returns the player to the level. If
// replay.cpp can't read a recording of that level, the launch opens the
// hangar.

#include "ios.h"

#include "loadsave.h"
#include "prefapi.h"
#include "rap.h"

// True from the start of a level until the player next enters the hangar.
static bool in_level = false;

// SETUP.INI stores one more than the slot of the pilot in RESUME.FIL, or 0
// for no pilot. The stored value is offset by one because slot numbers start
// at 0. -1 can't mean no pilot, because the engine deletes a setting that is
// set to -1.
static const char *const section = "Resume", *const option = "Pilot";

static void save(void)
{
	resumeflag = 1;
	const int saved = RAP_SavePlayer();
	resumeflag = 0;

	INI_PutPreferenceLong(section, option, saved ? filepos + 1 : 0);
}

bool ios_resume_pending(void)
{
	return INI_GetPreferenceLong(section, option, 0) > 0;
}

bool ios_resume(void)
{
	filepos = INI_GetPreferenceLong(section, option, 0) - 1;

	// Resume once. If loading the file ends the app, the next launch starts
	// at the main menu.
	INI_PutPreferenceLong(section, option, 0);

	resumeflag = 1;
	const int loaded = RAP_LoadPlayer();
	resumeflag = 0;

	if (loaded)
		ios_replay_load();

	return loaded;
}

void ios_save_resume(void)
{
	if (!ingameflag)
		INI_PutPreferenceLong(section, option, 0);
	else if (!in_level)
		save();
	else
		ios_replay_save();
}

void ios_hangar_entered(void)
{
	in_level = false;
	ios_replay_end();
}

void ios_level_starting(void)
{
	save();
	in_level = true;
	ios_replay_begin();
}
