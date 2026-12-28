// Composes a frame whose background scrolls by fractions of a game pixel.

#ifndef COMPOSE_H
#define COMPOSE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Writes `screen`, a `width` x `height` picture of palette indexes, to `out`
// at `n` times the height, using the palette `colors`. `pitch` is the length
// of a row of `out` in pixels.
//
// `ground` is the same picture with only the things that move with the
// background drawn. Where `screen` and `ground` match in the `cols` columns
// that start at `left`, the function copies the color of the `ground` pixel
// that is `shift` output rows further down. The ground therefore moves up by
// shift/n of a game pixel. Where the shifted row would be below the bottom of
// the picture, the pixel comes from the bottom row.
void compose_frame(uint32_t *out, int pitch, const uint8_t *screen, const uint8_t *ground, int width, int height,
                   int left, int cols, int n, int shift, const uint32_t colors[256]);

#ifdef __cplusplus
}
#endif

#endif // COMPOSE_H
