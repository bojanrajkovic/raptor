// Declares the functions that the engine calls in an iOS build.

#ifndef IOS_H
#define IOS_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

// Attaches the window to the app's scene. Call it after SDL_CreateWindow and
// before SDL shows the window.
void ios_init_window(SDL_Window *window);

// Where the game's picture and the unsafe strips are on the screen, in
// pixels.
typedef struct
{
	SDL_FRect picture;

	// The widths of the strips at the screen's left and right sides that
	// iOS marks as unsafe, such as the strip that holds a camera cutout.
	float left_inset, right_inset;
} IosLayout;

// Prepares the renderer for a frame, and returns where the picture is. Call
// it before drawing each frame.
//
// It sets the renderer's scale to the scale of the screen that's on, so
// that the app draws at that screen's resolution after iPhone Duo folds or
// unfolds. It also moves the picture off center where the picture would
// otherwise lie under a camera cutout. layout.h describes where the picture
// goes.
IosLayout ios_place_picture(SDL_Window *window);

// Asks the player for a new pilot's name and callsign in a system popup, and
// blocks until the player answers. The system keeps the popup above the
// screen keyboard, so the game's picture stays where it is.
//
// `name` and `callsign` are buffers of `size` bytes each. The popup's fields
// start with the text in the buffers. When the player chooses OK, the call
// copies the player's text into the buffers as ASCII and returns true. When
// the player chooses Cancel, it returns false.
bool ios_ask_pilot(char *name, char *callsign, size_t size);

// Moves the pointer to a finger's position, and presses the mouse button when
// that finger lifts. `type` is SDL_FINGERDOWN, SDL_FINGERMOTION, or
// SDL_FINGERUP. `x` and `y` are the finger's position in the game's 320x200
// picture. They're outside the picture's bounds when the finger is outside
// the picture.
void ios_touch(Uint32 type, SDL_FingerID id, float x, float y);

// Releases the mouse button when a click ends. Call it each time the engine
// reads its events.
void ios_touch_update(void);

// Reads and sets the pointer's position in the game's 320x200 picture. The
// engine's mouse code calls these in place of SDL's mouse functions.
void ios_touch_pointer(int *x, int *y);
void ios_touch_set_pointer(int x, int y);

// Presses or releases a button for a finger event, and returns whether a
// button handled the event. `x` and `y` are the finger's position as SDL
// reports it, in fractions of the picture's width and height. When this
// returns false, pass the event to ios_touch.
bool ios_buttons_touch(Uint32 type, SDL_FingerID id, float x, float y);

// Releases each button once its finger has lifted. Call it each time the
// engine reads its events.
void ios_buttons_update(void);

#ifdef __TVOS__
// Handles a key event, and returns whether it handled the event. When this
// returns false, pass the event to the engine. In a level, three keys of the
// Siri Remote press the buttons:
//   - Menu presses MENU.
//   - Play/Pause presses WEAPON.
//   - A click on the touch surface presses BOMB.
// When a key's release arrives less than 100 ms after the press, this
// function delays the release, and ios_buttons_update passes it to the
// engine 100 ms after the press.
bool ios_remote_key(const SDL_Event *event);
#endif

// Draws the buttons while the player flies the ship. Call it after the
// game's picture is drawn and before SDL_RenderPresent. `layout` is what
// ios_place_picture returned for this frame.
void ios_buttons_draw(SDL_Renderer *renderer, const IosLayout *layout);

// Returns whether the buttons are on the screen. While this returns true,
// the engine skips its own picture of the selected special weapon and its
// own row of megabombs, because the buttons show both.
bool ios_buttons_visible(void);

// Returns whether the display has refreshed since the last call. Sets
// `shown_at` to the time, in seconds on ios_now's clock, when a frame drawn
// now will be on the screen. It returns at once, and it returns false while
// the display isn't refreshing, such as when the app is in the background.
bool ios_frame_due(double *shown_at);

// Returns the current time in seconds, on the clock that ios_frame_due uses.
double ios_now(void);

// Syncs the pilot files with their copies in the app's iCloud Drive folder,
// then starts watching that folder for changes. Call it once at startup,
// after the engine chooses its save folder and before it reads a pilot file.
// Without iCloud, this function and ios_saves_sync leave the pilot files as
// they are.
void ios_saves_start(void);

// Syncs each pilot file with its copy in iCloud Drive. Call it after the
// game writes or deletes a pilot file.
void ios_saves_sync(void);

// Starts watching for the app to leave the foreground and to return to it.
// Call it once, after SDL starts.
void ios_watch_app(void);

// Requests a countdown from the next ios_countdown call. The app also
// requests a countdown when it leaves the foreground while the player flies
// the ship.
void ios_request_countdown(void);

// Counts down from 3 on the screen if a countdown was requested, and returns
// whether it counted. The game stands still meanwhile, so the player has
// time to put a finger down. The countdown starts once the app is in the
// foreground, and restarts from 3 if the app leaves the foreground. Call
// ios_countdown in a level, after each frame is shown.
bool ios_countdown(void);

// Returns the digit that the countdown shows, or 0 outside a countdown.
int ios_countdown_digit(void);

// The haptics that the phone plays, weakest first.
typedef enum
{
	IOS_HAPTIC_LIGHT,   // an enemy's shot hit the ship
	IOS_HAPTIC_MEDIUM,  // the ship flew into an enemy
	IOS_HAPTIC_HEAVY,   // a hit damaged the ship while its shield was low
} IosHaptic;

// Plays a haptic on the phone when `Haptic` is on in the settings file and
// the finger steers the ship. Call it where the engine rumbles a
// controller. The tvOS app defines ios_haptic as an empty function, because
// an Apple TV has no haptic engine.
#ifdef __TVOS__
static inline void ios_haptic(IosHaptic strength) { (void)strength; }
#else
void ios_haptic(IosHaptic strength);
#endif

// Makes a game controller steer the ship in a level if `controller` is true,
// and the finger otherwise. In a menu, the finger moves the pointer and a
// controller moves between items, whichever of them steers the ship.
void ios_use_controller(bool controller);

// Switches steering to the controller when `event` is a button press or a
// stick or trigger movement.
void ios_controller_event(const SDL_Event *event);

// Reads the recording of the level that was in progress when the app last
// left the foreground, if that level is the loaded pilot's next level. Call
// it after loading the pilot.
void ios_replay_load(void);

// Returns whether ios_replay_load read a recording whose level hasn't
// started yet. When it returns true, start the pilot's next level instead
// of opening the hangar.
bool ios_replay_pending(void);

// Starts recording a level, or starts playing back the recording that
// ios_replay_load read. Call it when a level starts from the hangar.
void ios_replay_begin(void);

// Stops recording and deletes the recording and its file. Call it when the
// player is back in the hangar.
void ios_replay_end(void);

// Returns whether the app is recording the level. It also returns true while
// the app plays a recording back.
bool ios_replay_recording(void);

// Returns whether the app is playing a recording back. During playback the
// level runs without sound or haptics and doesn't wait between ticks.
bool ios_replay_restoring(void);

// Records the player's input for this tick, or replaces it with the
// recording's input during playback. Call it once a tick, after the engine
// reads the input and before the engine uses the input.
void ios_replay_tick(void);

// Writes the recording to its file. Call it when the app leaves the
// foreground in a level.
void ios_replay_save(void);

// Returns whether a game was in progress when the app last left the
// foreground, which means that ios_resume has a pilot to load.
bool ios_resume_pending(void);

// Loads the pilot of the game that was in progress, and returns whether it
// loaded. The next launch starts at the main menu unless the app saves the
// pilot again.
bool ios_resume(void);

// Saves the pilot for ios_resume if a game is in progress outside a level.
// If no game is in progress, it clears the setting that marks a saved pilot,
// so the next launch starts at the main menu. In a level, it writes the
// level's recording and leaves unchanged the pilot that ios_level_starting
// saved.
void ios_save_resume(void);

// Tell the app when the player enters the hangar and when a level is about
// to start. ios_level_starting saves the pilot for ios_resume and starts the
// level's recording, and ios_hangar_entered deletes the recording.
void ios_hangar_entered(void);
void ios_level_starting(void);

#ifdef __cplusplus
}
#endif

#endif // IOS_H
