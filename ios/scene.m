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
#include "orientation.h"

#include "SDL_syswm.h"

static UIWindowScene *connectedScene;

// The game's window, which ios_init_window records.
static SDL_Window *sdlWindow;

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

@interface RaptorSceneDelegate : UIResponder <UIWindowSceneDelegate>
@end

@implementation RaptorSceneDelegate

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

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options
{
	connectedScene = (UIWindowScene *)scene;

	// prefersInterfaceOrientationLocked depends on how the device is held,
	// so update the lock when the device's orientation changes.
	[UIDevice.currentDevice beginGeneratingDeviceOrientationNotifications];
	[NSNotificationCenter.defaultCenter addObserverForName:UIDeviceOrientationDidChangeNotification object:nil queue:NSOperationQueue.mainQueue
	                                            usingBlock:^(NSNotification *notification) { update_orientation_lock(connectedScene); }];
}

// UIKit sends these lifecycle calls to the scene delegate instead of the app
// delegate, which is where SDL handles them.
- (void)sceneWillResignActive:(UIScene *)scene { SDL_OnApplicationWillResignActive(); }
- (void)sceneDidEnterBackground:(UIScene *)scene { SDL_OnApplicationDidEnterBackground(); }
- (void)sceneWillEnterForeground:(UIScene *)scene { SDL_OnApplicationWillEnterForeground(); }
- (void)sceneDidBecomeActive:(UIScene *)scene
{
	SDL_OnApplicationDidBecomeActive();

	// The system resets the lock preference when the app goes to the
	// background, so set it again.
	describe_window((UIWindowScene *)scene);
}

@end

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
	sdlWindow = window;
}

void ios_show_keyboard(float bottom)
{
	int width, height;
	SDL_GetWindowSize(sdlWindow, &width, &height);

	// SDL moves its view up so that this rectangle's lower edge stays above
	// the keyboard.
	const SDL_Rect typed = { 0, 0, width, (int)(bottom * height) };
	SDL_SetTextInputRect(&typed);
	SDL_StartTextInput();
}
