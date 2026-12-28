#include "compose.h"

void compose_frame(uint32_t *out, int pitch, const uint8_t *screen, const uint8_t *ground, int width, int height,
                   int left, int cols, int n, int shift, const uint32_t colors[256])
{
	for (int row = 0; row < height * n; ++row, out += pitch)
	{
		const int y = row / n;
		const int below = (row + shift) / n;
		const uint8_t *const from = ground + (below < height ? below : height - 1) * width;
		const uint8_t *const over = screen + y * width, *const under = ground + y * width;

		for (int x = 0; x < width; ++x)
			out[x] = colors[x >= left && x < left + cols && over[x] == under[x] ? from[x] : over[x]];
	}
}
