// The format of the file that holds a level's recording. replay.cpp explains
// what the recording is for.
//
// The file is a ReplayHeader followed by `count` ReplayTicks, in the byte
// order of the device that wrote it. Only that device reads it.

#ifndef REPLAYFILE_H
#define REPLAYFILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum
{
	REPLAY_MAGIC = 0x4c504552,  // "REPL"
	REPLAY_VERSION = 1,
};

typedef struct
{
	uint32_t magic, version;

	// The level: the sector, and the wave within the sector.
	int32_t game, wave;

	// The number of ticks that follow the header.
	uint32_t count;

	// The state of the game's random number generator after the last tick.
	int32_t seed;
} ReplayHeader;

// The player's input in one tick, stored as the four buttons and the ship's
// resulting position and picture.
typedef struct
{
	uint8_t buttons[4];
	int16_t x, y, pic;
} ReplayTick;

// Checks that `bytes` is a whole recording file that this version of the app
// wrote. If it is, sets `header` to point to its header and `ticks` to its
// first tick, both inside `bytes`, and returns true. `bytes` must be aligned
// for a ReplayHeader, as memory from malloc is.
bool replayfile_parse(const void *bytes, size_t size, const ReplayHeader **header, const ReplayTick **ticks);

#ifdef __cplusplus
}
#endif

#endif // REPLAYFILE_H
