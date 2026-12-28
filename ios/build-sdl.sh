#!/bin/sh
# Builds the SDL2 submodule into build/SDL2.xcframework, a static library for
# iOS and tvOS devices and simulators. Run it once, and again after you update
# the submodule.
#
# Current Xcode rejects the iOS 9 and tvOS 9 deployment targets in SDL's own
# Xcode project. This script builds SDL with newer deployment targets, and our
# project links the resulting library instead of including SDL's Xcode
# project. The script excludes the Metal shader source file. SDL's headers
# already contain a compiled copy of the shader, and compiling the source file
# requires Xcode's optional Metal Toolchain.
set -eu
cd "$(dirname "$0")"

build() {  # build <SDL target> <sdk>
	xcodebuild -quiet -project SDL/Xcode/SDL/SDL.xcodeproj \
		-target "$1" -configuration Release -sdk "$2" \
		ARCHS=arm64 IPHONEOS_DEPLOYMENT_TARGET=18.0 TVOS_DEPLOYMENT_TARGET=18.0 \
		EXCLUDED_SOURCE_FILE_NAMES=SDL_shaders_metal.metal \
		SYMROOT="$PWD/build/sdl" OBJROOT="$PWD/build/sdl/obj"
}

build "Static Library-iOS" iphoneos
build "Static Library-iOS" iphonesimulator
build "Static Library-tvOS" appletvos
build "Static Library-tvOS" appletvsimulator

rm -rf build/SDL2.xcframework
xcodebuild -create-xcframework \
	-library build/sdl/Release-iphoneos/libSDL2.a \
	-library build/sdl/Release-iphonesimulator/libSDL2.a \
	-library build/sdl/Release-appletvos/libSDL2.a \
	-library build/sdl/Release-appletvsimulator/libSDL2.a \
	-output build/SDL2.xcframework
