// Decides where the game's picture goes on a screen with a camera cutout, and
// how large the picture is while the screen keyboard is showing.

#ifndef LAYOUT_H
#define LAYOUT_H

#ifdef __cplusplus
extern "C" {
#endif

// Returns the picture's left edge. `screen_w` and `picture_w` are the widths
// of the screen and of the picture. `left_inset` and `right_inset` are the
// widths of the strips at the screen's sides that iOS marks as unsafe, such
// as the strip that holds a camera cutout. All five values are in the same
// unit.
//
// The picture is centered when a centered picture clears both strips.
// Otherwise it moves the shortest distance that clears both. A picture too
// wide to clear both strips goes against the screen's edge on the side with
// the narrower strip, where the wider strip covers the least of the picture.
float layout_picture_x(float screen_w, float picture_w, float left_inset, float right_inset);

// Returns the factor that scales the picture to fit above the screen
// keyboard, or 1 when the picture already fits. `screen_h` and `picture_h`
// are the heights of the screen and of the picture, and
// `keyboard_h` is the height of the part of the screen that the keyboard
// covers. All three values are in the same unit.
float layout_keyboard_shrink(float screen_h, float picture_h, float keyboard_h);

#ifdef __cplusplus
}
#endif

#endif // LAYOUT_H
