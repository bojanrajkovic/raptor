// Draws three buttons over a level and reports their touches to the engine.
//
// MENU sends the Esc key. In a level, Esc opens "Abort Mission ?", and the game
// stops until the player answers, so MENU also pauses. WEAPON holds the
// second mouse button down and BOMB holds the third. In touch mode the engine
// selects the next special weapon on the second mouse button and drops a
// megabomb on the third.
//
// The renderer draws the buttons after the game's picture, in screen pixels,
// so the buttons can lie in the black bars beside the picture. It also draws
// the countdown digit from pause.cpp after the picture, in screen pixels.

#include "ios.h"

#include <vector>

#include "demo.h"
#include "entypes.h"
#include "fileids.h"
#include "gfxapi.h"
#include "glbapi.h"
#include "input.h"
#include "objects.h"
#include "ptrapi.h"
#include "rap.h"

// Returns whether the player is steering the ship in a level. input.cpp
// defines it.
bool IPT_MouseGrab(void);

// Passes a key event to the engine's keyboard code. kbdapi.cpp defines it.
void I_HandleKeyboardEvent(SDL_Event *sdlevent);

// The description of each kind of object, including the object's picture.
// objects.cpp defines it.
extern OBJ_LIB obj_lib[S_LAST_OBJECT];

enum { MENU, WEAPON, BOMB, BUTTONS };

struct Button
{
	// Where the button is drawn, in screen pixels.
	SDL_FRect rect;

	// Whether a finger holds the button down, and which finger.
	bool down;
	SDL_FingerID finger;

	// Whether the Esc key or mouse button that this button controls is down,
	// and the SDL_GetTicks time when a finger last pressed this button.
	bool held;
	Uint32 pressed;
};

static Button squares[BUTTONS];

// The screen's size in pixels at the last draw, and where the picture and
// the unsafe strips were.
static int screen_w, screen_h;
static IosLayout layout;

// The engine reads the Esc key and the mouse buttons once a tick, and a tick
// lasts 43 ms. A tap can be shorter than a tick, so a button stays pressed
// for at least this many milliseconds.
static const Uint32 shortest_press = 100;

// An SDL texture copied from the engine's sprite `item`, and the sprite's
// width and height.
struct Icon
{
	SDL_Texture *texture;
	int item, w, h;
};

static Icon weapon_icon, bomb_icon, count_icon, digit_icon;

// Returns true while the player flies the ship with the finger or, on tvOS,
// with the Siri Remote. It returns false during a recorded demo, which flies
// the ship without the player. It also returns false while a controller
// steers, because the controller has its own buttons.
static bool playing(void)
{
	return IPT_MouseGrab() && demo_mode != DEMO_PLAYBACK && control == I_MOUSE;
}

// A television doesn't sense touches, so the tvOS app never shows the
// buttons.
bool ios_buttons_visible(void)
{
#ifdef __TVOS__
	return false;
#else
	return playing();
#endif
}

static void place_buttons(void)
{
	const float size = 0.16f * screen_h, menu_size = 0.1f * screen_h, margin = 0.04f * screen_h;

	const float left = layout.left_inset + margin, right = screen_w - layout.right_inset - margin;

	squares[MENU].rect = { right - menu_size, margin, menu_size, menu_size };
	squares[WEAPON].rect = { right - size, screen_h - margin - size, size, size };
	squares[BOMB].rect = { left, screen_h - margin - size, size, size };
}

// Passes a press or a release of the Esc key to the engine's keyboard code.
static void send_esc(Uint32 type)
{
	SDL_Event event = {};
	event.type = type;
	event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
	event.key.keysym.scancode = SDL_SCANCODE_ESCAPE;
	event.key.keysym.sym = SDLK_ESCAPE;
	I_HandleKeyboardEvent(&event);
}

// Presses or releases the Esc key or mouse button that button `i` controls.
static void hold(int i, bool held)
{
	squares[i].held = held;

	if (i == MENU)
		send_esc(held ? SDL_KEYDOWN : SDL_KEYUP);
	else if (i == WEAPON)
		mouseb2 = held;
	else
		mouseb3 = held;
}

bool ios_buttons_touch(Uint32 type, SDL_FingerID id, float x, float y)
{
	if (type == SDL_FINGERDOWN)
	{
		if (!ios_buttons_visible())
			return false;

		const SDL_FRect *picture = &layout.picture;
		const SDL_FPoint point = { picture->x + x * picture->w, picture->y + y * picture->h };

		for (int i = 0; i < BUTTONS; ++i)
		{
			Button *button = &squares[i];

			if (button->down || !SDL_PointInFRect(&point, &button->rect))
				continue;

			button->down = true;
			button->finger = id;
			button->pressed = SDL_GetTicks();

			// The engine maps the mouse buttons to fixed actions in touch
			// mode, whatever the settings file maps them to.
			touchmode = 1;

			if (!button->held)
				hold(i, true);

			return true;
		}

		return false;
	}

	for (int i = 0; i < BUTTONS; ++i)
	{
		Button *button = &squares[i];

		if (!button->down || button->finger != id)
			continue;

		if (type == SDL_FINGERUP)
			button->down = false;

		return true;
	}

	return false;
}

#ifdef __TVOS__
// For a swipe on the Siri Remote, SDL sends an arrow key's press and release
// at the same instant. A menu in the engine reads every waiting event and
// then checks each key's state, so it finds the key already released. This
// list stores each release that arrives less than `shortest_press` ms after
// its press, and ios_buttons_update passes the release to the engine once
// the press is `shortest_press` ms old.
static std::vector<SDL_Event> late_releases;

// The SDL_GetTicks time of each key's last press.
static Uint32 key_pressed[SDL_NUM_SCANCODES];

// Returns the button that a key of the Siri Remote presses in a level, or -1
// for any other key.
static int remote_button(SDL_Scancode key)
{
	switch (key)
	{
	case SDL_SCANCODE_ESCAPE:  // the Menu button
		return MENU;
	case SDL_SCANCODE_PAUSE:   // the Play/Pause button
		return WEAPON;
	case SDL_SCANCODE_RETURN:  // a click on the touch surface
		return BOMB;
	default:
		return -1;
	}
}

bool ios_remote_key(const SDL_Event *event)
{
	const SDL_KeyboardEvent *key = &event->key;
	const SDL_Scancode code = key->keysym.scancode;
	const int i = remote_button(code);

	if (key->type == SDL_KEYDOWN)
	{
		if (i >= 0 && playing())
		{
			if (!key->repeat)
			{
				squares[i].pressed = SDL_GetTicks();
				touchmode = 1;
				if (!squares[i].held)
					hold(i, true);
			}

			return true;
		}

		if (!key->repeat)
		{
			// Pass the delayed release of this key's last press to the
			// engine now, so that it comes before this press.
			for (size_t j = 0; j < late_releases.size(); ++j)
			{
				if (late_releases[j].key.keysym.scancode == code)
				{
					I_HandleKeyboardEvent(&late_releases[j]);
					late_releases.erase(late_releases.begin() + j);
					break;
				}
			}

			key_pressed[code] = SDL_GetTicks();
		}

		return false;
	}

	// ios_buttons_update releases the Esc key or mouse button that this
	// button controls, so drop the key's release.
	if (i >= 0 && squares[i].held)
		return true;

	if (!SDL_TICKS_PASSED(SDL_GetTicks(), key_pressed[code] + shortest_press))
	{
		late_releases.push_back(*event);
		return true;
	}

	return false;
}
#endif

void ios_buttons_update(void)
{
#ifdef __TVOS__
	for (size_t i = 0; i < late_releases.size();)
	{
		if (SDL_TICKS_PASSED(SDL_GetTicks(), key_pressed[late_releases[i].key.keysym.scancode] + shortest_press))
		{
			I_HandleKeyboardEvent(&late_releases[i]);
			late_releases.erase(late_releases.begin() + i);
		}
		else
		{
			++i;
		}
	}
#endif

	const Uint32 now = SDL_GetTicks();

	for (int i = 0; i < BUTTONS; ++i)
	{
		const Button *button = &squares[i];

		if (button->held && !button->down && SDL_TICKS_PASSED(now, button->pressed + shortest_press))
			hold(i, false);
	}
}

// Loads the engine's sprite `item` into `icon`, unless `icon` already has
// that sprite. A sprite is a list of runs of
// pixels, each with its position in the sprite, and the list ends at a run
// whose offset is -1.
static void load_icon(Icon *icon, SDL_Renderer *renderer, int item)
{
	if (icon->texture != NULL && icon->item == item)
		return;

	if (icon->texture != NULL)
		SDL_DestroyTexture(icon->texture);

	const char *data = GLB_GetItem(item);
	const GFX_PIC *header = (const GFX_PIC *)data;

	icon->item = item;
	icon->w = LE_LONG(header->width);
	icon->h = LE_LONG(header->height);

	std::vector<Uint32> pixels(icon->w * icon->h, 0);

	data += sizeof(GFX_PIC);

	for (;;)
	{
		const GFX_SPRITE *run = (const GFX_SPRITE *)data;

		if (LE_LONG(run->offset) == -1)
			break;

		data += sizeof(GFX_SPRITE);

		Uint32 *out = &pixels[LE_LONG(run->y) * icon->w + LE_LONG(run->x)];

		for (int i = 0; i < LE_LONG(run->length); ++i)
		{
			// The game's palette holds 6-bit red, green, and blue.
			const Uint8 *color = (const Uint8 *)&palette[(Uint8)data[i] * 3];

			out[i] = (Uint32)color[0] << 26 | (Uint32)color[1] << 18 | (Uint32)color[2] << 10 | 0xff;
		}

		data += LE_LONG(run->length);
	}

	icon->texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, icon->w, icon->h);
	SDL_UpdateTexture(icon->texture, NULL, pixels.data(), icon->w * sizeof(Uint32));
	SDL_SetTextureBlendMode(icon->texture, SDL_BLENDMODE_BLEND);
	SDL_SetTextureScaleMode(icon->texture, SDL_ScaleModeNearest);
}

// Draws a button's square, with a faint outline when `usable` is false, as
// for BOMB when the megabombs run out.
static void draw_square(SDL_Renderer *renderer, const Button *button, bool usable)
{
	const SDL_FRect *rect = &button->rect;
	const float line = rect->w / 32;

	SDL_SetRenderDrawColor(renderer, 0, 0, 0, button->down ? 160 : 70);
	SDL_RenderFillRectF(renderer, rect);

	const SDL_FRect edges[4] = {
		{ rect->x, rect->y, rect->w, line },
		{ rect->x, rect->y + rect->h - line, rect->w, line },
		{ rect->x, rect->y + line, line, rect->h - 2 * line },
		{ rect->x + rect->w - line, rect->y + line, line, rect->h - 2 * line },
	};

	SDL_SetRenderDrawColor(renderer, 255, 255, 255, usable ? 150 : 50);
	SDL_RenderFillRectsF(renderer, edges, 4);
}

// Draws an icon in the middle of a button, at the largest whole multiple of
// the icon's size that covers at most 70% of the button.
static void draw_icon(SDL_Renderer *renderer, const Button *button, const Icon *icon, bool usable)
{
	const SDL_FRect *rect = &button->rect;
	const int larger = icon->w > icon->h ? icon->w : icon->h;
	const int scale = SDL_max(1, (int)(0.7f * rect->w / larger));
	const SDL_FRect to = {
		rect->x + (rect->w - scale * icon->w) / 2,
		rect->y + (rect->h - scale * icon->h) / 2,
		(float)scale * icon->w,
		(float)scale * icon->h,
	};

	SDL_SetTextureAlphaMod(icon->texture, usable ? 255 : 80);
	SDL_RenderCopyF(renderer, icon->texture, NULL, &to);
}

void ios_buttons_draw(SDL_Renderer *renderer, const IosLayout *frame_layout)
{
	if (!ios_buttons_visible())
		return;

	// The engine draws in the picture's 320x200 units and inside the
	// picture, and it clears the screen with the current draw color. Draw in
	// screen pixels and on the whole screen here, and put the engine's
	// settings back afterward.
	Uint8 r, g, b, a;
	float scale_x, scale_y;
	SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
	SDL_RenderGetScale(renderer, &scale_x, &scale_y);
	SDL_RenderSetScale(renderer, 1, 1);
	SDL_RenderSetViewport(renderer, NULL);
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

	layout = *frame_layout;
	SDL_GetRendererOutputSize(renderer, &screen_w, &screen_h);
	place_buttons();

	// MENU shows two upright bars.
	const SDL_FRect *menu = &squares[MENU].rect;
	const float bar = menu->w / 6;
	const SDL_FRect bars[2] = {
		{ menu->x + 2 * bar, menu->y + menu->h / 4, bar, menu->h / 2 },
		{ menu->x + 3.5f * bar, menu->y + menu->h / 4, bar, menu->h / 2 },
	};
	draw_square(renderer, &squares[MENU], true);
	SDL_RenderFillRectsF(renderer, bars, 2);

	// WEAPON shows the special weapon that the ship has ready.
	const bool has_weapon = plr.sweapon != -1;
	draw_square(renderer, &squares[WEAPON], has_weapon);
	if (has_weapon)
	{
		load_icon(&weapon_icon, renderer, obj_lib[plr.sweapon].item);
		draw_icon(renderer, &squares[WEAPON], &weapon_icon, true);
	}

	// BOMB shows a bomb and, in the button's bottom right corner, how many
	// megabombs the ship has. The ship has at most five, so the count is one
	// digit.
	const int bombs = OBJS_GetAmt(S_MEGA_BOMB);
	draw_square(renderer, &squares[BOMB], bombs > 0);
	load_icon(&bomb_icon, renderer, FILE1df_SMBOMB_PIC);
	draw_icon(renderer, &squares[BOMB], &bomb_icon, bombs > 0);
	if (bombs > 0)
	{
		const SDL_FRect *bomb = &squares[BOMB].rect;

		load_icon(&count_icon, renderer, FILE105_N0_PIC + bombs);

		const float h = 0.25f * bomb->h, w = h * count_icon.w / count_icon.h, gap = bomb->w / 16;
		const SDL_FRect to = { bomb->x + bomb->w - gap - w, bomb->y + bomb->h - gap - h, w, h };

		SDL_RenderCopyF(renderer, count_icon.texture, NULL, &to);
	}

	// During a countdown, dim the picture and draw the digit in its middle,
	// a quarter as tall as the picture.
	const int digit = ios_countdown_digit();
	if (digit != 0)
	{
		const SDL_FRect *picture = &layout.picture;

		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 110);
		SDL_RenderFillRectF(renderer, picture);

		load_icon(&digit_icon, renderer, FILE105_N0_PIC + digit);

		const float h = picture->h / 4, w = h * digit_icon.w / digit_icon.h;
		const SDL_FRect to = { picture->x + (picture->w - w) / 2, picture->y + (picture->h - h) / 2, w, h };

		SDL_RenderCopyF(renderer, digit_icon.texture, NULL, &to);
	}

	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
	SDL_SetRenderDrawColor(renderer, r, g, b, a);
	SDL_RenderSetScale(renderer, scale_x, scale_y);
	ios_place_picture(SDL_RenderGetWindow(renderer));
}
