# Raptor
Based on the reverse-engineered codebase from Raptor Call Of The Shadows by nukeykt

## Media
Click on the thumbnail to watch some videos showing the project in action  

[![IMAGE ALT TEXT HERE](https://img.youtube.com/vi/Nt2HfchiudY/0.jpg)](https://www.youtube.com/channel/UCedmTTlonJK5DvkiMpA_teQ)
## Information
Original Raptor Call Of The Shadows author Scott Host is working on a new modernized version of the classic called Raptor Remixed. If you are a Raptor fan it would be cool if you would support the project on Kickstarter. For more information visit [www.mking.com](https://www.mking.com)

## Quick start
Release builds are available for Windows, macOS and Android.
To download the latest release build for your platform, click [Download](https://github.com/skynettx/raptor/releases/latest).
Then install the downloaded release build on your system by following the instructions of the installer.
You then need to obtain the assets (GLB files) of the shareware or full version 1.2 or higher yourself and copy them into the installation directory or the external system specific directory.
That's it now Raptor is ready to play.
For those who want to build themselves or who want more configuration information, continue below otherwise you're done here.

## Installing
You need the original assets (GLB files) from Raptor Call Of The Shadows shareware or full version 1.2 or higher.
Important: No older versions before 1.2 are compatible! You have to take care of these files yourself.  
The assets can be loaded from the current working directory (Raptor directory) or from the external system specific directory.
**Please note that the release build version 0.8.0 does not support the external system specific directory and manages all assets, config and save files in the current working directory.**
The external system specific directories are the following:
```
 Windows: Users\Username\AppData\Roaming\Raptor\  
 Linux: ~/.local/share/Raptor/
 macOS: ~/Library/Application Support/Raptor/
 Android: storage/emulated/0/Android/data/com.raptor.skynettx/files/
```
The config file `SETUP.INI` and the save files are also loaded and saved in these folders.
On other systems that are not officially supported, the Raptor directory is used for loading and saving the config file and the save files.  
Copy the `raptor.exe` (Windows) or `raptor` (Linux or macOS) from build directory to Raptor directory. 
Under Windows copy the file `SDL.dll` from `include\SDL2-devel-2.28.2-VC\SDL2-2.28.2\lib\x86\` for 32 bit installation or for 64 bit installation from 
`include\SDL2-devel-2.28.2-VC\SDL2-2.28.2\lib\x64\` to Raptor directory.
Under Linux install lib-sdl2 from the packagemanager of your respective distro. When you use macOS install lib-sdl2 from dmg or from a packagemanager like brew etc. 
On an Android device, the APK can be installed via your preferred file manager.
### Shareware
Copy the following files to Raptor or external system specific directory:  
```
FILE0000.GLB  
FILE0001.GLB  
```
### Full version
Copy the following files to Raptor or external system specific directory:  
```
FILE0000.GLB  
FILE0001.GLB  
FILE0002.GLB  
FILE0003.GLB  
FILE0004.GLB  
```
### Configuration
Raptor has a built-in setup that can be used for configuration at startup.
If you do not run the setup on the first start, a default configuration under Windows, Linux, macOS and Android is applied.
Alternatively, `SETUP.INI` can also be edited manually as follows.
Copy the `SETUP(ADLIB).INI` or the `SETUP(MIDI).INI` (MIDI is currently not supported on Android) file from build directory to external system specific directory (Windows, Linux, macOS and Android) or Raptor directory (only systems that are not officially supported) and rename it to `SETUP.INI`.  
For MIDI support via TinySoundFont (currently not supported on Android), you need a GM-compatible soundfont in SF2 format, e.g., FluidR3_GM.sf2.
You can specify the path to the soundfont in the `SETUP.INI` file:  
`SoundFont=SoundFont.sf2`  
To play with one of the following input devices set `Control=0` under the [Setup] section in the `SETUP.INI` file to:  
`Control=0` Keyboard  
`Control=1` Mouse  
`Control=2` Joystick (Game Controller)  
Haptic (Game Controller rumble support) can be switched off or on under the [Setup] section in the `SETUP.INI` file:  
`Haptic=0`  
`Haptic=1`  
If you want to turn off the menu pointer control via the joystick in mode `Control=2` and enable the new joystick menu control in all 
input modes, set under the [Setup] section in the `SETUP.INI` file:  
`joy_ipt_MenuNew=0`  
`joy_ipt_MenuNew=1`  
System MIDI support (Windows Multimedia, Linux ALSA, macOS CoreAudio and macOS CoreMIDI) can be switched off or on in the [Setup] section in the `SETUP.INI` file:  
`sys_midi=0`  
`sys_midi=1`  
For Windows Multimedia under Windows, the MIDI device is set under the [Setup] section in `SETUP.INI` file:  
`winmm_mpu_device=0`  
Client and port for ALSA MIDI under Linux, is set under the [Setup] section in the `SETUP.INI` file:  
`alsa_output_client=128`  
`alsa_output_port=0`  
To use a software synthesizer with ALSA MIDI, install for example timidity and soundfont-fluid from the packagemanager of your distro.  
CoreAudio support on macOS with software synthesizer DLS synth can be switched off or on under the [Setup] section in the `SETUP.INI` file:  
`core_dls_synth=0`  
`core_dls_synth=1`  
If you want to use CoreMIDI under macOS, `core_dls_synth=0` must be switched off in the `SETUP.INI` file.  
You can set the CoreMIDI port under the [Setup] section in the `SETUP.INI` file as follows:  
`core_midi_port=0`  
To display the text mode ending screen after the game quits in fullscreen mode set under the [Video] section in the `SETUP.INI` file:  
`txt_fullscreen=0`  
`txt_fullscreen=1`  
To disable or enable the display of the setup at startup set under the [Setup] section in the `SETUP.INI` file:  
`setup_menu=0`  
`setup_menu=1`  

## Build
The project supports the compilers msvc, gcc and clang.  
When you have installed git on your system you can clone the repository by type in `git clone https://github.com/skynettx/raptor.git`.
The following steps apply to Windows, Linux, and macOS. For Android, please continue reading in the Android section.
CMake is required to generate project files or makefiles.
In the root of the repository type:
```
mkdir build
cd build
```
Subsequently, a project file of your choice or a makefile can be generated using CMake.
`-DCMAKE_BUILD_TYPE=Release` can be replaced with `-DCMAKE_BUILD_TYPE=Debug` for Debug or Release configuration.

### Windows
A project file for Visual Studio 2022 is created as follows:
```
# 32 bit
cmake -G "Visual Studio 17" -DCMAKE_BUILD_TYPE=Release -A Win32 ..
# or 64 bit
cmake -G "Visual Studio 17" -DCMAKE_BUILD_TYPE=Release -A x64 ..
```
A project file for CodeBlocks:
```
cmake -G "CodeBlocks - Unix Makefiles" -DCMAKE_BUILD_TYPE=Release ..
```
Or a makefile:
```
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release ..
```
The project can then be built using your preferred IDE or Make.
If you build using Make, type:
```
make
```

### Linux
Please remember to install the required dependencies lib-sdl2. In some distros there is an extra libsdl2-dev package like Debian or Ubuntu.  
To build for the native system architecture, type the following:
```
cmake -DCMAKE_BUILD_TYPE=Release ..
```
Or, to force a 32-bit build on a 64-bit multilib system, type:
```
cmake -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_C_FLAGS=-m32 -DCMAKE_BUILD_TYPE=Release ..
```
Then type in the following:
```
make
```

### macOS
Install the required dependencies lib-sdl2. Replace `-DCMAKE_OSX_ARCHITECTURES=x86_64` with `-DCMAKE_OSX_ARCHITECTURES=arm64` to define the target architecture.
Type in:
```
cmake -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_BUILD_TYPE=Release ..
make 
```
Alternatively, an Xcode project file can also be created:
```
cmake -G "Xcode" -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_BUILD_TYPE=Release ..
```

### Android
Make sure CMake is installed in your Android Studio environment.
If this is the case, open the `android\` project folder in Android Studio and build the APK.

### iOS
The iOS app builds with Xcode and [XcodeGen](https://github.com/yonaskolb/XcodeGen), not with CMake.
Xcode copies the game's GLB files into the app, so import them before you build.
In the root of the repository type:
```
git submodule update --init ios/SDL ios/GeneralUser-GS
ios/build-sdl.sh
ios/import-data.sh /path/to/the/folder/with/your/GLB/files
cd ios
xcodegen
```
`ios/build-sdl.sh` builds SDL2 as a static library and takes a few minutes. Run it again only after the submodule changes.
`ios/import-data.sh` stops with an error if `FILE0000.GLB` or `FILE0001.GLB` is missing from the folder.
`ios/make-icon.py` draws the icons of both apps and the tvOS Top Shelf images.
The generated files are in the repository, so run `uv run ios/make-icon.py` only after you change the script.
Then open `ios/Raptor.xcodeproj` in Xcode and run the `Raptor` scheme.
To run the app on a device, first set `DEVELOPMENT_TEAM` in `ios/project.yml` to your own team and run `xcodegen` again.
The app has the iCloud capability.
To sign the app, Xcode needs an account for that team in its Accounts settings.

The app plays its music as General MIDI through the [GeneralUser GS](https://github.com/mrbumpy409/GeneralUser-GS) soundfont, which Xcode copies into the app.
To hear the AdLib emulator instead, set `CardType=5` under `[Music]` in `SETUP.INI`.

In the menus, the hangar, and the shop, the pointer follows your finger and clicks when the finger lifts.
The hangar shows the name of the room under the pointer, so you can slide from room to room and lift to enter the room you want.
When you create a pilot, a popup asks for the pilot's name and callsign.
Tap the clipboard on the pilot form to open the popup again.

In a level, drag anywhere to move the ship by the distance that your finger moves.
The ship follows at the same top speed as with a mouse or the keyboard.
The guns fire while your finger is down.

Three buttons show over a level:

| Button | Where | What it does |
| --- | --- | --- |
| Two bars | Top right | Opens "Abort Mission ?". The game stops until you answer, so this is also how you pause. |
| The selected special weapon | Bottom right | Selects the next special weapon. |
| A bomb and a number | Bottom left | Drops a megabomb. The number is how many megabombs the ship has. |

The weapon button is faint while the ship has no special weapon, and the bomb button is faint while it has no megabomb.
While the buttons show, the game hides its own picture of the selected special weapon and its own row of megabombs.

A game controller also works.
In a level, the ship follows whichever you used last, the controller or your finger, and the three buttons disappear while the controller steers.

| Controller | In a level | In a menu |
| --- | --- | --- |
| Left stick or direction pad | Steers the ship | Moves between items |
| A or right trigger | Fires the guns | Selects (A only) |
| B or left trigger | Selects the next special weapon | Goes back (B only) |
| X or left shoulder | Drops a megabomb | |
| Start (Menu) | Pauses | Selects |
| Back (View) | Opens "Abort Mission ?" | Goes back |

The phone plays a haptic when a shot hits the ship, when the ship flies into an enemy, and when a hit damages the ship while its shield is low.
While a controller steers, it rumbles instead.
`Haptic=0` under `[Setup]` in `SETUP.INI` turns both off.

The game advances a level in steps called ticks, 23.3 of them a second, and draws one frame for each tick.
The app shows a frame at every refresh of the display, up to 120 a second.
For each frame, it draws the tick's sprites, shadows, and shots again, each part of the way from where the tick before drew it to where this tick drew it.
It draws the ship ahead of the tick, toward where your finger will put it next, so that the ship keeps up with your finger.
The background, the objects on the ground, and the shadows scroll in steps smaller than a game pixel.

A level stops while the app is out of the foreground.
When the app returns, the level counts down from 3 before it goes on, which gives you time to put a finger down.
It counts down the same way after you answer NO to "Abort Mission ?".

If iOS ends the app during a game, the next launch skips the intro and the main menu and opens the hangar, with the pilot as it was when the app left the foreground.
If the app was in a level, the next launch starts that level again.
The app plays the level forward at high speed from its record of what you did, up to the moment the app left the foreground, and then counts down from 3.
The app stores the pilot in `RESUME.FIL`, which is separate from the files that Save Pilot writes.
It stores the record of the level in `LEVEL.RPL`.
`ios/replayfile_test.c` tests how the app reads `LEVEL.RPL`.
The command to build and run it is in the comment at the top of the file.

With iCloud Drive on, the app keeps a copy of each pilot file, `CHAR0000.FIL` to `CHAR0009.FIL`, in a Raptor folder in iCloud Drive.
The Files app and a Mac show that folder.
When you save a pilot, the app updates the copy.
When another device updates the copy, the app replaces its own pilot file with the new copy.
When you delete a pilot, the app replaces its copy with an empty file, and the other devices delete their pilot too.
If two devices change the same pilot before either one syncs, the app keeps the pilot that reached iCloud Drive first.
It saves the other pilot in the same folder under a name such as `CHAR0000 (replaced 2026-01-31 12.00.00).FIL`.
To get that pilot back, give the file the name of a pilot file that is empty or isn't in the folder.
The settings and the files for resuming a game stay on the device.
Without iCloud Drive, the pilots stay on the device.
`ios/savesync_test.c` tests how the app chooses which file replaces the other.

The app stays in landscape.
On an iPad and on an iPhone Duo's inner screen, iOS rotates an app's window with the device regardless of the orientations the app lists.
There, the app asks iOS to lock the window's orientation while the window is in landscape.
It releases the lock only while the device is held in the opposite landscape orientation, so that iOS can turn the window over.
`ios/orientation_test.c` tests when the app locks the orientation, and its first lines give the command to run it.

The picture keeps its 4:3 shape and fills the screen's height.
The app centers the picture unless a centered picture would lie under a camera cutout at the screen's side.
On an iPhone Duo's outer screen, the picture is too wide to clear the cutout, so it lies against the opposite side.
The app keeps a level's buttons out of the strip that holds the cutout. On the outer screen, one button then covers a corner of the playfield.
`ios/layout_test.c` tests where the picture goes.
On an iPhone Duo, the app draws at the resolution of the screen that's on.
It stores `SETUP.INI` and the save files in its `Library/Application Support/Raptor` folder.

### tvOS
The Xcode project from the iOS steps also builds an Apple TV app.
Run the `RaptorTV` scheme.
The app has the same bundle identifier as the iOS app, so both use the same iCloud Drive folder.

The Siri Remote controls the app:

| Siri Remote | In a level | In a menu |
| --- | --- | --- |
| Touch surface | Steers the ship as you drag. The guns fire while your finger is on the surface. | Moves between items as you swipe |
| Click on the touch surface | Drops a megabomb | Selects |
| Play/Pause | Selects the next special weapon | |
| Menu | Opens "Abort Mission ?" | Goes back |

A game controller works as it does in the iOS app.
The three buttons over a level and the haptics are iOS only.

tvOS can delete the files in any folder that an app writes to.
The app stores `SETUP.INI` and the save files in its `Library/Caches/Raptor` folder, which tvOS can empty while the app isn't running.
With iCloud Drive on, the app restores the pilots from their iCloud Drive copies at the next launch.

## License
Raptor is licensed under the [GPLv2](https://github.com/skynettx/raptor/blob/master/LICENSE) or later.  
Raptor for Android is licensed under the [GPLv3](https://github.com/skynettx/raptor/blob/master/pkg/android/license/LICENSE) to be compatible with Apache 2.0 licensed libraries.  
The iOS app includes the GeneralUser GS soundfont by S. Christian Collins, under the license in `ios/GeneralUser-GS/documentation/LICENSE.txt`.

## FAQ
1. No audio under Linux:  
Make sure you get all the necessary ALSA and or PulseAudio dependencies from the packagemanager of your distro. 
2. Where can i change the video settings:  
The video settings can be set in the config file `SETUP.INI`. To toggle fullscreen mode on edit under the [Video] section `fullscreen=0`
to `fullscreen=1`. Or aspect ratio mode off `aspect_ratio_correct=1` to `aspect_ratio_correct=0`. 

## Thanks
Special thanks to [nukeykt](https://github.com/nukeykt) and [wel97459](https://github.com/wel97459) for their great work on the reconstructed source code.
Big thanks to [Scott Host](https://www.mking.com) for his great support.
Also many thanks to [schellingb](https://github.com/schellingb) for the great TinySoundFont library and to all contributors from the
[chocolate-doom project](https://github.com/chocolate-doom) for the awesome libtextscreen.


 




