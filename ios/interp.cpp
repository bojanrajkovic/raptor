// Draws frames between a level's ticks.
//
// The game runs 23.3 ticks a second and draws one frame per tick. This file
// shows a frame at every display refresh instead. During a tick, the engine's
// drawing functions record each call here. Until the next tick, this file
// makes the frame for each refresh by copying the tick's background and then
// repeating the recorded calls. Each call draws part of the way from where
// the tick before drew the same object to where this tick drew it. So the
// picture is up to one tick behind the game.
//
// The player's ship is the exception. A finger moves the pointer that steers
// it, and a ship that trails the finger by a tick feels slow. So each frame
// draws the ship part of the way from this tick's position to where the
// pointer will put it next tick.
//
// Each frame repeats every call at a whole game pixel. The background scrolls
// only one pixel a tick, and at that rate the ground seems to shimmer. So the
// app displays a tall frame, which has more rows than the engine's frame. In
// the tall frame, the background, the objects on the ground, and the shadows
// move by fractions of a game pixel. compose.h describes how compose_frame
// builds it.

#include "interp.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "compose.h"
#include "ios.h"

#include "demo.h"
#include "flame.h"
#include "gfxapi.h"
#include "input.h"
#include "ptrapi.h"
#include "rap.h"
#include "shadow.h"
#include "tile.h"

// Draws the shadow that a ship in the air casts on the ground. shadow.cpp
// defines this function.
void SHADOW_Draw(char *pic, int x, int y);

enum Kind { OP_SPRITE, OP_SHADE, OP_LINE, OP_SHADOW, OP_FLAME_UP, OP_FLAME_DOWN };

// One recorded drawing call.
struct Op
{
	Kind kind;

	// The object that the call draws, whether the call draws something that
	// moves with the background (a ground object or a shadow), and how many
	// calls drew the object before this one. A call pairs with the call that
	// had the same object, kind, and count in the tick before.
	const void *key;
	bool ground;
	int count;

	// Whether the call draws the player's ship or something attached to it.
	bool ship;

	// The arguments of the call. `a`, `b`, and `c` are the arguments after
	// the position: the shade for OP_SHADE, the far end and the color for
	// OP_LINE, and the width and the frame for OP_FLAME_UP and OP_FLAME_DOWN.
	char *pic;
	int x, y;
	int a, b, c;

	// How far the call's position moved since the tick before, or 0 if the
	// call has no pair.
	int dx, dy;
};

bool interp_recording = false;

// This tick's calls, and those of the tick before.
static std::vector<Op> ops, before;

static const void *key = NULL;
static bool key_ground = false;
static bool key_ship = false;
static int key_count = 0;

static const size_t screen_size = SCREENWIDTH * SCREENHEIGHT;

// The screen after this tick's background was drawn, and the frame that the
// engine drew for this tick.
static char background[screen_size], frame[screen_size];

// The in-between frame with only the things that move with the background
// drawn, and how far into the tick that frame is. `tall_due` is true while
// TILE_DisplayScreen shows an in-between frame.
static char ground[screen_size];
static float tall_time;
static bool tall_due = false;

// A pixel that the engine drew without a recorded call. `draw` copies these
// pixels into each in-between frame, so that repeating every call where the
// tick drew it reproduces the engine's frame exactly.
struct Fix
{
	int offset;
	char value;
};

static std::vector<Fix> fixes;

// The engine reuses a game object's memory once the object is gone, so a call
// can pair with a different object's call. interp_end pairs two calls only
// when they are at most this many pixels apart.
static const int furthest_move = 32;

// The length of a tick in seconds. A tick is three counts of the 70 Hz
// counter.
static const double tick_time = 3.0 / 70;

static void record(Kind kind, char *pic, int x, int y, int a, int b, int c)
{
	const Op op = { kind, key, key_ground || kind == OP_SHADOW, key != NULL ? key_count++ : 0, key_ship, pic, x, y, a, b, c, 0, 0 };

	ops.push_back(op);
}

void interp_sprite(char *pic, int x, int y)
{
	record(OP_SPRITE, pic, x, y, 0, 0, 0);
}

void interp_shade(int opt, char *pic, int x, int y)
{
	record(OP_SHADE, pic, x, y, opt, 0, 0);
}

void interp_line(int x, int y, int x2, int y2, int color)
{
	record(OP_LINE, NULL, x, y, x2, y2, color);
}

void interp_shadow(char *pic, int x, int y)
{
	record(OP_SHADOW, pic, x, y, 0, 0, 0);
}

void interp_flame(bool up, int x, int y, int width, int frame)
{
	record(up ? OP_FLAME_UP : OP_FLAME_DOWN, NULL, x, y, width, frame, 0);
}

void interp_key(const void *object, bool ground)
{
	key = object;
	key_ground = ground;
	key_ship = object == &plr;
	key_count = 0;
}

void interp_ship_key(const void *object)
{
	interp_key(object, false);
	key_ship = true;
}

const void *interp_object(void)
{
	return key;
}

// Sets `dx` and `dy` to how far the pointer will move the ship in the next
// tick, as IPT_GetMouse and IPT_MovePlayer work it out. Returns false when
// something other than the pointer steers the ship.
static bool next_step(int *dx, int *dy)
{
	if (demo_mode == DEMO_PLAYBACK || control != I_MOUSE || startendwave != -1)
		return false;

	const int x = SDL_clamp(cur_mx - (playerx + PLAYERWIDTH / 2), -10, 10);
	const int y = SDL_clamp(cur_my - (playery + PLAYERHEIGHT / 2), -10, 10);

	*dx = SDL_clamp(playerx + x, PLAYERMINX, PLAYERMAXX - PLAYERWIDTH) - playerx;
	*dy = SDL_clamp(playery + y, MINPLAYERY, MAXPLAYERY) - playery;

	return true;
}

// Draws the frame for the time `t`, which runs from 0 when the tick began to
// 1 when the next tick begins. When `ahead` is true, it draws the ship ahead
// of the tick, as this file's opening comment describes. When `ground_only`
// is true, it makes only the calls that draw things that move with the
// background.
static void draw(float t, bool ahead, bool ground_only)
{
	memcpy(displaybuffer, background, screen_size);

	int step_x = 0, step_y = 0;
	if (ahead)
		ahead = next_step(&step_x, &step_y);

	const bool recording = interp_recording;
	interp_recording = false;

	for (size_t i = 0; i < ops.size(); ++i)
	{
		const Op &op = ops[i];
		if (ground_only && !op.ground)
			continue;

		int x, y;
		if (ahead && op.ship)
		{
			x = (int)lroundf(step_x * t);
			// compose_frame shifts the ship's shadow up by 1 - t pixels with
			// the rest of the ground, so move the shadow down by 1 - t here.
			y = (int)lroundf(step_y * t + (op.ground && scroll_flag ? 1 - t : 0));
		}
		else
		{
			x = -(int)lroundf(op.dx * (1 - t));
			y = -(int)lroundf(op.dy * (1 - t));
		}

		switch (op.kind)
		{
		case OP_SPRITE:
			GFX_PutSprite(op.pic, op.x + x, op.y + y);
			break;

		case OP_SHADE:
			GFX_ShadeShape(op.a, op.pic, op.x + x, op.y + y);
			break;

		case OP_LINE:
			GFX_Line(op.x + x, op.y + y, op.a + x, op.b + y, op.c);
			break;

		case OP_SHADOW:
			SHADOW_Draw(op.pic, op.x + x, op.y + y);
			break;

		case OP_FLAME_UP:
			FLAME_Up(op.x + x, op.y + y, op.a, op.b);
			break;

		case OP_FLAME_DOWN:
			FLAME_Down(op.x + x, op.y + y, op.a, op.b);
			break;
		}
	}

	interp_recording = recording;

	for (size_t i = 0; i < fixes.size(); ++i)
		displaybuffer[fixes[i].offset] = fixes[i].value;
}

void interp_begin(void)
{
	before.swap(ops);
	ops.clear();

	memcpy(background, displaybuffer, screen_size);

	interp_key(NULL, false);
	interp_recording = true;
}

void interp_end(void)
{
	interp_recording = false;

	// A ground object moves down a pixel with the background on each tick
	// that the background scrolls. compose_frame already moves the object by
	// this pixel, so subtract the pixel from the distance that the object
	// moved.
	const int scroll = scroll_flag ? 1 : 0;

	for (size_t i = 0; i < ops.size(); ++i)
	{
		Op &op = ops[i];

		if (op.key == NULL)
			continue;

		for (size_t j = 0; j < before.size(); ++j)
		{
			const Op &old = before[j];

			if (old.key != op.key || old.kind != op.kind || old.count != op.count)
				continue;

			const int dx = op.x - old.x, dy = op.y - old.y - (op.ground ? scroll : 0);

			if (abs(dx) <= furthest_move && abs(dy) <= furthest_move)
			{
				op.dx = dx;
				op.dy = dy;
			}

			break;
		}
	}

	// Find the pixels that repeating the calls doesn't reproduce.
	memcpy(frame, displaybuffer, screen_size);

	fixes.clear();
	draw(1, false, false);

	for (size_t i = 0; i < screen_size; ++i)
	{
		if (displaybuffer[i] != frame[i])
		{
			const Fix fix = { (int)i, frame[i] };
			fixes.push_back(fix);
		}
	}

	memcpy(displaybuffer, frame, screen_size);
}

bool interp_show(int end_count)
{
	// When the tick before ended, in seconds on ios_now's clock.
	static double start = 0;

	bool shown = false;
	double shown_at;

	while (GFX_GetFrameCount() < end_count)
	{
		if (!ios_frame_due(&shown_at))
			continue;

		tall_time = (float)SDL_clamp((shown_at - start) / tick_time, 0.0, 1.0);
		draw(tall_time, true, true);
		memcpy(ground, displaybuffer, screen_size);
		draw(tall_time, true, false);

		tall_due = true;
		TILE_DisplayScreen();
		tall_due = false;

		shown = true;
	}

	start = ios_now();

	// Copy the engine's own frame back to the screen buffer.
	memcpy(displaybuffer, frame, screen_size);

	return shown;
}

SDL_Texture *interp_tall_texture(SDL_Renderer *renderer, const SDL_Surface *screen, SDL_Texture *upscaled)
{
	static SDL_Texture *texture = NULL;
	static int texture_n = 0;

	if (!tall_due)
		return NULL;

	// Give the tall frame as many rows as the upscaled texture that
	// I_FinishUpdate draws it into, so that all rows have the same height on
	// that texture.
	int height;
	if (SDL_QueryTexture(upscaled, NULL, NULL, NULL, &height) != 0)
		return NULL;

	const int n = height / SCREENHEIGHT;
	if (n != texture_n)
	{
		SDL_DestroyTexture(texture);
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREENWIDTH, SCREENHEIGHT * n);
		texture_n = texture != NULL ? n : 0;
		if (texture != NULL)
			SDL_SetTextureScaleMode(texture, SDL_ScaleModeNearest);
	}

	void *pixels;
	int pitch;
	if (texture == NULL || SDL_LockTexture(texture, NULL, &pixels, &pitch) != 0)
	{
		SDL_Log("interp_tall_texture: %s", SDL_GetError());
		return NULL;
	}

	Uint32 colors[256];
	for (int i = 0; i < 256; ++i)
	{
		const SDL_Color c = screen->format->palette->colors[i];
		colors[i] = 0xff000000u | (Uint32)c.r << 16 | (Uint32)c.g << 8 | c.b;
	}

	const int shift = scroll_flag ? (int)lroundf((1 - tall_time) * n) : 0;
	compose_frame((uint32_t *)pixels, pitch / 4, (const uint8_t *)screen->pixels, (const uint8_t *)ground,
	              SCREENWIDTH, SCREENHEIGHT, MAP_LEFT, 288, n, shift, colors);

	SDL_UnlockTexture(texture);
	return texture;
}
