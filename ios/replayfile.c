#include "replayfile.h"

bool replayfile_parse(const void *bytes, size_t size, const ReplayHeader **header, const ReplayTick **ticks)
{
	if (size < sizeof(ReplayHeader))
		return false;

	const ReplayHeader *const found = bytes;

	if (found->magic != REPLAY_MAGIC || found->version != REPLAY_VERSION)
		return false;

	// Compute the size in 64 bits, so that a huge count can't wrap around
	// to a size that matches.
	if ((uint64_t)size != sizeof(ReplayHeader) + (uint64_t)found->count * sizeof(ReplayTick))
		return false;

	*header = found;
	*ticks = (const ReplayTick *)(found + 1);
	return true;
}
