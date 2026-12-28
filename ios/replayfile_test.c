// Checks replayfile.c. Build and run on any machine:
//   cc -o /tmp/replayfile_test ios/replayfile.c ios/replayfile_test.c && /tmp/replayfile_test

#include "replayfile.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Returns a recording file of `count` ticks in memory from malloc, and sets
// `size` to its length.
static void *make_file(uint32_t count, size_t *size)
{
	*size = sizeof(ReplayHeader) + count * sizeof(ReplayTick);

	ReplayHeader *const header = calloc(1, *size);
	assert(header != NULL);

	header->magic = REPLAY_MAGIC;
	header->version = REPLAY_VERSION;
	header->game = 1;
	header->wave = 4;
	header->count = count;
	header->seed = 12345;

	ReplayTick *const ticks = (ReplayTick *)(header + 1);
	for (uint32_t i = 0; i < count; ++i)
		ticks[i].x = (int16_t)i;

	return header;
}

int main(void)
{
	const ReplayHeader *header;
	const ReplayTick *ticks;
	size_t size;

	// A whole file parses, and the ticks start right after the header.
	void *file = make_file(3, &size);
	assert(replayfile_parse(file, size, &header, &ticks));
	assert(header->game == 1 && header->wave == 4 && header->count == 3 && header->seed == 12345);
	assert(ticks[0].x == 0 && ticks[2].x == 2);

	// A file that is shorter than a header, or cut short before or within
	// its ticks, doesn't parse.
	assert(!replayfile_parse(file, 0, &header, &ticks));
	assert(!replayfile_parse(file, sizeof(ReplayHeader) - 1, &header, &ticks));
	assert(!replayfile_parse(file, sizeof(ReplayHeader), &header, &ticks));
	assert(!replayfile_parse(file, size - 1, &header, &ticks));

	// A file with no ticks is still a whole file.
	((ReplayHeader *)file)->count = 0;
	assert(replayfile_parse(file, sizeof(ReplayHeader), &header, &ticks));

	// A file that is longer than its count says doesn't parse.
	((ReplayHeader *)file)->count = 2;
	assert(!replayfile_parse(file, size, &header, &ticks));

	// A file whose count is so large that the size of its ticks wraps around
	// in 32 bits doesn't parse.
	// 0x1999999a ticks of 10 bytes are 4 bytes more than 2^32.
	assert(sizeof(ReplayTick) == 10);
	((ReplayHeader *)file)->count = 0x1999999a;
	assert(!replayfile_parse(file, sizeof(ReplayHeader) + 4, &header, &ticks));

	// A file with another magic number or another version doesn't parse.
	((ReplayHeader *)file)->count = 3;
	((ReplayHeader *)file)->magic = REPLAY_MAGIC + 1;
	assert(!replayfile_parse(file, size, &header, &ticks));
	((ReplayHeader *)file)->magic = REPLAY_MAGIC;
	((ReplayHeader *)file)->version = REPLAY_VERSION + 1;
	assert(!replayfile_parse(file, size, &header, &ticks));

	free(file);

	printf("replayfile: ok\n");
	return 0;
}
