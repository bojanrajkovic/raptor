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

#include "SDL_syswm.h"

static UIWindowScene *connectedScene;

@interface RaptorSceneDelegate : UIResponder <UIWindowSceneDelegate>
@end

@implementation RaptorSceneDelegate

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options
{
	connectedScene = (UIWindowScene *)scene;
}

// UIKit sends these lifecycle calls to the scene delegate instead of the app
// delegate, which is where SDL handles them.
- (void)sceneWillResignActive:(UIScene *)scene { SDL_OnApplicationWillResignActive(); }
- (void)sceneDidEnterBackground:(UIScene *)scene { SDL_OnApplicationDidEnterBackground(); }
- (void)sceneWillEnterForeground:(UIScene *)scene { SDL_OnApplicationWillEnterForeground(); }
- (void)sceneDidBecomeActive:(UIScene *)scene { SDL_OnApplicationDidBecomeActive(); }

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
}
