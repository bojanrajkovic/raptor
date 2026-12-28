#include "layout.h"

float layout_picture_x(float screen_w, float picture_w, float left_inset, float right_inset)
{
	const float centered = (screen_w - picture_w) / 2;
	const float rightmost = screen_w - right_inset - picture_w;

	if (left_inset <= rightmost)
		return centered < left_inset ? left_inset : centered > rightmost ? rightmost : centered;

	if (left_inset > right_inset)
		return screen_w - picture_w;

	return right_inset > left_inset ? 0 : centered;
}
