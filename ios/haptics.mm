// Plays the phone's haptics where the engine rumbles a game controller.

#import <UIKit/UIKit.h>

#include "ios.h"

#include "demo.h"
#include "input.h"
#include "rap.h"

void ios_haptic(IosHaptic strength)
{
	// Skip the haptic while a controller steers the ship, because the
	// controller rumbles instead, and while a recorded demo or the recording
	// of an interrupted level flies it.
	if (!haptic || control == I_JOYSTICK || demo_mode == DEMO_PLAYBACK || ios_replay_restoring())
		return;

	static UIImpactFeedbackGenerator *generators[3];
	if (generators[0] == nil)
	{
		generators[IOS_HAPTIC_LIGHT] = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
		generators[IOS_HAPTIC_MEDIUM] = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
		generators[IOS_HAPTIC_HEAVY] = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleHeavy];
	}

	[generators[strength] impactOccurred];
}
