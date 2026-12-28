// SDL2 predates the UIScene app lifecycle, and at launch iOS 27 terminates any
// app that hasn't adopted it. This file defines the scene delegate class that
// Info.plist specifies. The delegate forwards the scene's lifecycle calls to
// SDL, and ios_init_window moves SDL's window into the scene so that iOS
// displays the window.
//
// shortcut: this file adds the scene support that SDL2 lacks. Delete it if the
// engine moves to SDL3.

#import <UIKit/UIKit.h>

#include "ios.h"
#include "layout.h"
#if !TARGET_OS_TV
#include "orientation.h"
#endif

#include "SDL_syswm.h"

static UIWindowScene *connectedScene;

// An Apple TV's window never turns, so the tvOS app leaves out the code that
// keeps the window in landscape.
#if !TARGET_OS_TV

// Whether the system turns this window with the device whatever orientations
// Info.plist lists, as it does on iPad and on iPhone Duo's inner screen. Such
// a window stays in landscape only while the app has its orientation locked.
// See prefersInterfaceOrientationLocked below.
static bool window_follows_device = false;

// The number of quarter turns from the device's orientation to the window's
// on this screen, or -1 until the app has computed it. See orientation.h.
static int window_turns = -1;

// The size of the window that the two variables above describe.
static CGSize described_window;

// After the device turns, the system turns an unlocked window to match it
// well within this time.
static const int64_t settle_time = NSEC_PER_SEC / 2;

// Tells the system to read prefersInterfaceOrientationLocked from the root
// view controller again.
static void update_orientation_lock(UIWindowScene *scene)
{
	if (@available(iOS 26.0, *))
	{
		// The app computes window_turns from a window that matches the
		// device. An unlocked window matches once the device has been held
		// the same way for settle_time.
		if (window_follows_device && window_turns < 0)
		{
			const UIDeviceOrientation held = UIDevice.currentDevice.orientation;
			dispatch_after(dispatch_time(DISPATCH_TIME_NOW, settle_time), dispatch_get_main_queue(), ^{
				UIWindowSceneGeometry *const geometry = scene.effectiveGeometry;
				if (!window_follows_device || window_turns >= 0 || geometry.isInterfaceOrientationLocked || UIDevice.currentDevice.orientation != held)
					return;

				window_turns = orientation_turns((int)geometry.interfaceOrientation, (int)held);
				if (window_turns >= 0)
					update_orientation_lock(scene);
			});
		}

		for (UIWindow *window in scene.windows)
			[window.rootViewController setNeedsUpdateOfPrefersInterfaceOrientationLocked];
	}
}

// Checks again whether the system turns this window with the device, after
// the window moves to another screen or changes size. To check, it asks the
// system to turn the window to landscape. The system rejects that request
// only for a window that it turns with the device. The request succeeds
// without changing a window that the system keeps in landscape.
static void describe_window(UIWindowScene *scene)
{
	const CGSize size = scene.coordinateSpace.bounds.size;
	const bool same_window = MIN(size.width, size.height) == MIN(described_window.width, described_window.height) &&
	                         MAX(size.width, size.height) == MAX(described_window.width, described_window.height);
	if (!same_window)
	{
		described_window = size;
		window_follows_device = false;
		window_turns = -1;

		UIWindowSceneGeometryPreferencesIOS *const landscape = [[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:UIInterfaceOrientationMaskLandscape];
		[scene requestGeometryUpdateWithPreferences:landscape
		                               errorHandler:^(NSError *error) {
			dispatch_async(dispatch_get_main_queue(), ^{
				window_follows_device = true;
				update_orientation_lock(scene);
			});
		}];
	}

	update_orientation_lock(scene);
}

#endif // !TARGET_OS_TV

@interface RaptorSceneDelegate : UIResponder <UIWindowSceneDelegate>
@end

@implementation RaptorSceneDelegate

#if !TARGET_OS_TV
// Updates the lock when the window's geometry changes, because
// prefersInterfaceOrientationLocked depends on the window's orientation.
- (void)windowScene:(UIWindowScene *)windowScene didUpdateEffectiveGeometry:(UIWindowSceneGeometry *)previousEffectiveGeometry API_AVAILABLE(ios(26.0))
{
	UIWindowSceneGeometry *const geometry = windowScene.effectiveGeometry;

	// The system has just turned the window to match the device.
	if (window_follows_device && geometry.interfaceOrientation != previousEffectiveGeometry.interfaceOrientation)
	{
		const int turns = orientation_turns((int)geometry.interfaceOrientation, (int)UIDevice.currentDevice.orientation);
		if (turns >= 0)
			window_turns = turns;
	}

	// The app released the lock because the device is held in the opposite
	// landscape orientation. Ask the system to compare the window's
	// orientation with the device's again, so that it turns the window over.
	// On iPad the system leaves the window as it is until the device turns
	// again.
	if (previousEffectiveGeometry.isInterfaceOrientationLocked && !geometry.isInterfaceOrientationLocked)
	{
		for (UIWindow *window in windowScene.windows)
			[window.rootViewController setNeedsUpdateOfSupportedInterfaceOrientations];
	}

	describe_window(windowScene);
}
#endif // !TARGET_OS_TV

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options
{
	connectedScene = (UIWindowScene *)scene;

#if !TARGET_OS_TV
	// prefersInterfaceOrientationLocked depends on how the device is held,
	// so update the lock when the device's orientation changes.
	[UIDevice.currentDevice beginGeneratingDeviceOrientationNotifications];
	[NSNotificationCenter.defaultCenter addObserverForName:UIDeviceOrientationDidChangeNotification object:nil queue:NSOperationQueue.mainQueue
	                                            usingBlock:^(NSNotification *notification) { update_orientation_lock(connectedScene); }];
#endif
}

// UIKit sends these lifecycle calls to the scene delegate instead of the app
// delegate, which is where SDL handles them.
- (void)sceneWillResignActive:(UIScene *)scene { SDL_OnApplicationWillResignActive(); }
- (void)sceneDidEnterBackground:(UIScene *)scene { SDL_OnApplicationDidEnterBackground(); }
- (void)sceneWillEnterForeground:(UIScene *)scene { SDL_OnApplicationWillEnterForeground(); }
- (void)sceneDidBecomeActive:(UIScene *)scene
{
	SDL_OnApplicationDidBecomeActive();

#if !TARGET_OS_TV
	// The system resets the lock preference when the app goes to the
	// background, so set it again.
	describe_window((UIWindowScene *)scene);
#endif
}

@end

#if !TARGET_OS_TV

// SDL reads the interface orientation from UIApplication's
// statusBarOrientation, which UIKit reports only for an app without scenes.
// In an app with scenes, SDL assumes portrait and resizes its view to portrait
// dimensions each time the app becomes active. This subclass overrides
// statusBarOrientation to return the scene's orientation. Info.plist sets the
// subclass as the app's principal class.
@interface RaptorApplication : UIApplication
@end

@implementation RaptorApplication

- (UIInterfaceOrientation)statusBarOrientation
{
	return connectedScene.effectiveGeometry.interfaceOrientation;
}

@end

// The system reads this setting from the window's root view controller, which
// is SDL's, so this category adds the method to SDL's class.
@interface SDL_uikitviewcontroller : UIViewController
@end

@implementation SDL_uikitviewcontroller (RaptorSettings)

// On iPad and on iPhone Duo's inner screen, the system turns the window with
// the device, whatever orientations Info.plist lists. While this method
// returns YES, the system locks the window in its current orientation. So the
// method returns YES for a landscape window, and the window stays in
// landscape when the device turns upright. It returns NO while the device is
// held in the opposite landscape orientation, so that the system can turn the
// window over. A window that opens in portrait stays in portrait until the
// device first turns. The system rejects a request to turn such a window.
- (BOOL)prefersInterfaceOrientationLocked API_AVAILABLE(ios(26.0))
{
	return window_follows_device &&
	       orientation_keep_locked((int)self.view.window.windowScene.effectiveGeometry.interfaceOrientation, (int)UIDevice.currentDevice.orientation, window_turns);
}

@end

#endif // !TARGET_OS_TV

// Counts the display's refreshes for ios_frame_due. `frame:` runs at each
// refresh on the clock's own thread, because the game's thread runs its run
// loop less often than the display refreshes.
@interface RaptorFrameClock : NSObject
@end

// `frame:` signals this once for each refresh.
static dispatch_semaphore_t frameSignal;

// The time when a frame drawn after the latest refresh will be on the screen.
static double frameTime;

@implementation RaptorFrameClock

- (void)frame:(CADisplayLink *)link
{
	frameTime = link.targetTimestamp;
	dispatch_semaphore_signal(frameSignal);
}

- (void)run:(CADisplayLink *)link
{
	[link addToRunLoop:NSRunLoop.currentRunLoop forMode:NSDefaultRunLoopMode];
	[NSRunLoop.currentRunLoop run];
}

@end

static void start_frame_clock(void)
{
	frameSignal = dispatch_semaphore_create(0);

	RaptorFrameClock *clock = [[RaptorFrameClock alloc] init];

	// The scene's display link follows the scene from one display to another.
	CADisplayLink *link;
	if (@available(iOS 27.0, tvOS 27.0, *))
		link = [connectedScene displayLinkWithTarget:clock selector:@selector(frame:)];
	else
		link = [CADisplayLink displayLinkWithTarget:clock selector:@selector(frame:)];

	// Ask for the display's fastest rate. An iPhone refreshes faster than
	// 60 Hz only when Info.plist sets CADisableMinimumFrameDurationOnPhone,
	// so this app sets it.
	link.preferredFrameRateRange = CAFrameRateRangeMake(80, 120, 120);

	[NSThread detachNewThreadSelector:@selector(run:) toTarget:clock withObject:link];
}

void ios_init_window(SDL_Window *window)
{
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if (!SDL_GetWindowWMInfo(window, &info))
	{
		SDL_Log("ios_init_window: %s", SDL_GetError());
		return;
	}

	// The game's main() can start before UIKit connects the scene.
	while (connectedScene == nil)
		[[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.01]];

	info.info.uikit.window.windowScene = connectedScene;

	start_frame_clock();
}

bool ios_frame_due(double *shown_at)
{
	bool due = false;

	while (dispatch_semaphore_wait(frameSignal, DISPATCH_TIME_NOW) == 0)
		due = true;

	*shown_at = frameTime;
	return due;
}

double ios_now(void)
{
	return CACurrentMediaTime();
}

IosLayout ios_place_picture(SDL_Window *window)
{
	IosLayout layout = { 0 };
	SDL_Renderer *const renderer = SDL_GetRenderer(window);
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if (!SDL_GetWindowWMInfo(window, &info))
		return layout;

	UIWindow *const uiWindow = info.info.uikit.window;
	int logical_w, logical_h;
	SDL_RenderGetLogicalSize(renderer, &logical_w, &logical_h);

	// The scale of the renderer's layer is the number of pixels in a point.
	// SDL sets it once, from the screen that's on when SDL creates the
	// renderer. iPhone Duo's two screens have different scales, so set the
	// scale again after a fold or an unfold.
	CAMetalLayer *const layer = (__bridge CAMetalLayer *)SDL_RenderGetMetalLayer(renderer);
	const CGFloat scale = uiWindow.screen.nativeScale;
	if (layer != nil && layer.contentsScale != scale)
	{
		layer.contentsScale = scale;
		layer.drawableSize = CGSizeMake(layer.bounds.size.width * scale, layer.bounds.size.height * scale);

		// Set the logical size again so that SDL recalculates the picture's
		// size.
		SDL_RenderSetLogicalSize(renderer, logical_w, logical_h);
	}

	int screen_w, screen_h;
	float scale_x, scale_y;
	SDL_GetRendererOutputSize(renderer, &screen_w, &screen_h);
	SDL_RenderGetScale(renderer, &scale_x, &scale_y);

	const float pixels_in_point = screen_w / uiWindow.bounds.size.width;
	layout.left_inset = uiWindow.safeAreaInsets.left * pixels_in_point;
	layout.right_inset = uiWindow.safeAreaInsets.right * pixels_in_point;

	// The renderer's viewport is the picture's place on the screen, in whole
	// game pixels. SDL centers it. Calculate the viewport for each frame.
	// SDL rounds the viewport that it reports, so reading the viewport and
	// setting it again can move the picture.
	const float picture_w = logical_w * scale_x, picture_h = logical_h * scale_y;
	const float x = layout_picture_x(screen_w, picture_w, layout.left_inset, layout.right_inset);
	const SDL_Rect viewport = {
		(int)(x / scale_x),
		(int)((screen_h - picture_h) / 2 / scale_y),
		logical_w,
		logical_h,
	};
	SDL_RenderSetViewport(renderer, &viewport);

	layout.picture = (SDL_FRect){ viewport.x * scale_x, viewport.y * scale_y, picture_w, picture_h };
	return layout;
}

bool ios_ask_pilot(char *name, char *callsign, size_t size)
{
	UIAlertController *const alert = [UIAlertController alertControllerWithTitle:@"New Pilot" message:nil preferredStyle:UIAlertControllerStyleAlert];
	char *const texts[2] = { name, callsign };
	NSString *const labels[2] = { @"Name", @"Callsign" };

	for (int i = 0; i < 2; ++i)
	{
		NSString *const text = @(texts[i]), *const label = labels[i];
		[alert addTextFieldWithConfigurationHandler:^(UITextField *field) {
			field.text = text;
			field.placeholder = label;
			field.autocapitalizationType = UITextAutocapitalizationTypeAllCharacters;
			field.autocorrectionType = UITextAutocorrectionTypeNo;
		}];
	}

	__block bool answered = false, accepted = false;
	[alert addAction:[UIAlertAction actionWithTitle:@"Cancel" style:UIAlertActionStyleCancel handler:^(UIAlertAction *action) {
		answered = true;
	}]];
	UIAlertAction *const ok = [UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action) {
		answered = accepted = true;
	}];
	[alert addAction:ok];
	// Pressing Return triggers the preferred action.
	alert.preferredAction = ok;

#if TARGET_OS_TV
	// SDL stops the Siri Remote's presses from reaching UIKit so that the
	// game receives them. The popup needs UIKit to receive them while it's
	// open.
	SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, "1");
#endif

	// SDL's window is the scene's only window. On tvOS it isn't the key
	// window, and UIKit gives focus and the remote's presses only to a popup
	// in the key window.
	UIWindow *const window = connectedScene.windows.firstObject;
	[window makeKeyWindow];
	[window.rootViewController presentViewController:alert animated:YES completion:nil];

	// UIKit draws the popup and delivers its input from the main thread's run
	// loop. The game's main() also runs on the main thread, so run that loop
	// here until the player answers.
	while (!answered)
		[[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.01]];

#if TARGET_OS_TV
	SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, "0");
#endif

	if (!accepted)
		return false;

	// The game's font has ASCII characters only. A lossy conversion turns a
	// letter with an accent into the plain letter.
	for (int i = 0; i < 2; ++i)
	{
		NSData *const ascii = [alert.textFields[i].text dataUsingEncoding:NSASCIIStringEncoding allowLossyConversion:YES];
		const size_t length = MIN(ascii.length, size - 1);
		memcpy(texts[i], ascii.bytes, length);
		texts[i][length] = '\0';
	}

	return true;
}
