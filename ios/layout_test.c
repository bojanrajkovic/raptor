// Checks layout.c. Build and run on any machine:
//   cc -o /tmp/layout_test ios/layout.c ios/layout_test.c && /tmp/layout_test

#include "layout.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
	// A screen with no unsafe strips centers the picture.
	assert(layout_picture_x(951, 892, 0, 0) == 29.5f);

	// On a wide phone, a centered picture clears the strip beside the camera,
	// so the picture stays centered.
	assert(layout_picture_x(852, 524, 59, 59) == 164);
	assert(layout_picture_x(852, 524, 59, 0) == 164);

	// A picture that would overlap a strip when centered moves just past that
	// strip.
	assert(layout_picture_x(700, 600, 80, 0) == 80);
	assert(layout_picture_x(700, 600, 0, 80) == 20);

	// iPhone Duo's outer screen is too narrow for the picture to clear the
	// camera's strip, so the picture goes against the other side.
	assert(layout_picture_x(678, 621, 84, 0) == 57);
	assert(layout_picture_x(678, 621, 0, 84) == 0);

	// With equal strips that it can't clear, the picture stays centered.
	assert(layout_picture_x(678, 621, 84, 84) == 28.5f);

	// With no screen keyboard, the picture stays the same size.
	assert(layout_keyboard_shrink(924, 924, 0) == 1);

	// When the keyboard covers half of a full-height picture, the picture
	// shrinks to half its size.
	assert(layout_keyboard_shrink(900, 900, 450) == 0.5f);

	// A picture that already fits above the keyboard stays the same size.
	assert(layout_keyboard_shrink(900, 400, 450) == 1);

	// When the keyboard covers the whole screen, the picture stays the same
	// size.
	assert(layout_keyboard_shrink(900, 900, 900) == 1);

	puts("layout: ok");
	return 0;
}
