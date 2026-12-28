// Decides where the game's picture goes on a screen with a camera cutout.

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

#ifdef __cplusplus
}
#endif

#endif // LAYOUT_H
