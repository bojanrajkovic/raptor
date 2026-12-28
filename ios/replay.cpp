// Returns the player to the middle of a level when the app starts again
// after iOS ended it there.
//
// A level's state follows from the pilot at its start and the player's input
// in each tick, because the level seeds the game's random number generator
// from its own number. So the app records the input of every tick, as the
// engine's demo recorder does, and writes the recording to a file when the
// app leaves the foreground. resume.cpp saves the pilot when the level
// starts. On the next launch, the app starts the same level with that pilot
// and plays the recording back without sound and without waiting between
// ticks. The playback takes a second or two. Then the player controls the
// ship again.

#include "ios.h"

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

#include "replayfile.h"

#include "demo.h"
#include "input.h"
#include "rap.h"
#include "tile.h"

// The folder for the game's files, and whether the engine uses it.
// loadsave.cpp defines them.
extern char cdpath[];
extern int cdflag;

// The state of the game's random number generator. rap.cpp defines it.
extern int wRandSeed;

// The input of each tick of the level so far.
static std::vector<ReplayTick> ticks;

// How many of `ticks` the level has played. It is less than the length of
// `ticks` only while the app plays back a recording from a file.
static size_t position = 0;

// Whether the player is in a level that started from the hangar.
static bool recording = false;

// Whether `ticks` came from a file and its level hasn't started yet.
static bool loaded = false;

// The state of the random number generator at the end of the recording from
// the file, and whether the level has just played that recording's last
// tick.
static int file_seed = 0;
static bool at_file_end = false;

// While playing back, the app shows one frame in this many, so that the
// player sees the level run forward.
static const size_t frames_skipped = 16;

static std::string file_name(void)
{
	return std::string(cdflag ? cdpath : "") + "LEVEL.RPL";
}

void ios_replay_load(void)
{
	loaded = false;

	FILE *const file = fopen(file_name().c_str(), "rb");
	if (file == NULL)
		return;

	fseek(file, 0, SEEK_END);
	const long size = ftell(file);
	rewind(file);

	void *const buffer = malloc(size > 0 ? size : 1);
	const bool read = buffer != NULL && size > 0 && fread(buffer, 1, size, file) == (size_t)size;
	fclose(file);

	// Delete the file before playback, so that the app plays a recording
	// back only once. If the app ends during playback, the next launch opens
	// the hangar.
	remove(file_name().c_str());

	const ReplayHeader *header;
	const ReplayTick *first;

	if (read && replayfile_parse(buffer, size, &header, &first) && header->count > 0 &&
	    header->game == cur_game && header->wave == game_wave[cur_game])
	{
		ticks.assign(first, first + header->count);
		file_seed = header->seed;
		loaded = true;
	}

	free(buffer);
}

bool ios_replay_pending(void)
{
	return loaded;
}

void ios_replay_begin(void)
{
	if (!loaded)
		ticks.clear();

	loaded = false;
	position = 0;
	at_file_end = false;
	recording = true;
}

void ios_replay_end(void)
{
	recording = false;
	ticks.clear();
	position = 0;

	remove(file_name().c_str());
}

bool ios_replay_recording(void)
{
	return recording && demo_mode == DEMO_OFF;
}

bool ios_replay_restoring(void)
{
	return ios_replay_recording() && position < ticks.size();
}

void ios_replay_tick(void)
{
	if (!ios_replay_recording())
		return;

	if (position < ticks.size())
	{
		const ReplayTick &tick = ticks[position++];

		for (int i = 0; i < 4; ++i)
			buttons[i] = tick.buttons[i];

		playerx = tick.x;
		playery = tick.y;
		player_cx = playerx + PLAYERWIDTH / 2;
		player_cy = playery + PLAYERHEIGHT / 2;
		playerpic = tick.pic;

		if (position % frames_skipped == 0)
			TILE_DisplayScreen();

		if (position == ticks.size())
		{
			at_file_end = true;
			ios_request_countdown();
		}

		return;
	}

	if (at_file_end)
	{
		at_file_end = false;

		// If the generator's state differs from the state in the file, the
		// level didn't play back as the player played it. The player then
		// returns to a level that differs from the one that they left.
		if (wRandSeed != file_seed)
			SDL_Log("replay: the random state is %d after %zu ticks, but the recording stored %d", wRandSeed, ticks.size(), file_seed);
	}

	ReplayTick tick;

	for (int i = 0; i < 4; ++i)
		tick.buttons[i] = (uint8_t)buttons[i];

	tick.x = (int16_t)playerx;
	tick.y = (int16_t)playery;
	tick.pic = (int16_t)playerpic;

	ticks.push_back(tick);
	position = ticks.size();
}

void ios_replay_save(void)
{
	if (!ios_replay_recording() || ticks.empty())
		return;

	ReplayHeader header;
	header.magic = REPLAY_MAGIC;
	header.version = REPLAY_VERSION;
	header.game = cur_game;
	header.wave = game_wave[cur_game];
	header.count = (uint32_t)ticks.size();
	header.seed = (position < ticks.size() || at_file_end) ? file_seed : wRandSeed;

	// Write a new file and then rename it to LEVEL.RPL, so that LEVEL.RPL
	// is never half written.
	const std::string name = file_name(), new_name = name + ".NEW";

	FILE *const file = fopen(new_name.c_str(), "wb");
	if (file == NULL)
	{
		SDL_Log("replay: can't write %s", new_name.c_str());
		return;
	}

	const bool written = fwrite(&header, sizeof(header), 1, file) == 1 &&
	                     fwrite(ticks.data(), sizeof(ReplayTick), ticks.size(), file) == ticks.size();

	if (fclose(file) != 0 || !written || rename(new_name.c_str(), name.c_str()) != 0)
	{
		SDL_Log("replay: can't write %s", name.c_str());
		remove(new_name.c_str());
	}
}
