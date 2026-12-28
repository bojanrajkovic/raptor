// Checks compose.c. Build and run on any machine:
//   cc -o /tmp/compose_test ios/compose.c ios/compose_test.c && /tmp/compose_test

#include "compose.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
	// A screen of 3 x 2 pixels, whose first and last columns are outside the
	// play area. In the middle column, the ground has color 10 above color
	// 20, and a sprite of color 99 covers the lower pixel.
	const uint8_t screen[6] = { 1, 10, 2, 3, 99, 4 };
	const uint8_t ground[6] = { 0, 10, 0, 0, 20, 0 };
	uint32_t colors[256], out[12];
	for (int i = 0; i < 256; ++i)
		colors[i] = i;

	// With no shift, each pixel is stretched to 2 rows.
	const uint32_t still[12] = { 1, 10, 2, 1, 10, 2, 3, 99, 4, 3, 99, 4 };
	compose_frame(out, 3, screen, ground, 3, 2, 1, 1, 2, 0, colors);
	assert(memcmp(out, still, sizeof(out)) == 0);

	// A shift of 1 row moves the ground up half a pixel. The sprite and the
	// side columns don't move. The sprite still covers the ground below it.
	const uint32_t half[12] = { 1, 10, 2, 1, 20, 2, 3, 99, 4, 3, 99, 4 };
	compose_frame(out, 3, screen, ground, 3, 2, 1, 1, 2, 1, colors);
	assert(memcmp(out, half, sizeof(out)) == 0);

	// Rows shifted past the bottom come from the bottom row.
	const uint8_t bare[6] = { 1, 10, 2, 3, 20, 4 };
	const uint32_t whole[12] = { 1, 20, 2, 1, 20, 2, 3, 20, 4, 3, 20, 4 };
	compose_frame(out, 3, bare, ground, 3, 2, 1, 1, 2, 2, colors);
	assert(memcmp(out, whole, sizeof(out)) == 0);

	puts("compose_test: ok");
	return 0;
}
