// Syncs each pilot file with a copy in the app's iCloud Drive folder.
//
// The game reads and writes the local files, CHAR0000.FIL to CHAR0009.FIL in
// its save folder. The remote files have the same names in the app's iCloud
// Drive folder. The Files app and a Mac show that folder, and iCloud syncs
// the remote files between devices. savesync.c decides which file of a pair
// replaces the other.
//
// When the player deletes a pilot, the sync replaces its remote file with an
// empty file. savesync.h explains why.
//
// The settings, and the files that resume.cpp and replay.cpp write, stay on
// the device. Those files store a game in progress on one device, and a
// volume or control setting that's right for one device can be wrong for
// another.

#import <Foundation/Foundation.h>

#include "SDL.h"

#include "ios.h"
#include "savesync.h"

#include "loadsave.h"
#include "rap.h"

// The folder for the game's files, and whether the engine uses it.
// loadsave.cpp defines them.
extern char cdpath[];
extern int cdflag;

// The Documents folder of the app's iCloud Drive folder, or nil when there's
// no iCloud account or iCloud Drive is off for the app.
static NSURL *remote_folder;

// Lists the remote files, downloaded or not, and reports their changes.
static NSMetadataQuery *query;

// When the query first finished listing the folder, or nil before that.
static NSDate *listed_at;

// shortcut: after an install, a restore from a backup, or a sign-in to iCloud,
// the first listing can be empty for a moment before the server's listing
// arrives. The query doesn't report whether a listing came from the server, so
// the app waits this long after each launch's first listing before it treats
// an unlisted file as a file that doesn't exist. Replace this wait with a
// server check if a sync ever uploads over another device's file. In that case
// the system keeps the replaced file as a conflict version, and
// keep_conflict_versions saves it as a file of its own.
static const NSTimeInterval EMPTY_LISTING_GRACE = 10;

// The size in bytes of one of the pilot's objects in a pilot file.
static const NSUInteger OBJECT_SIZE = 24;

static NSString *pilot_name(int slot)
{
	return [NSString stringWithFormat:@"CHAR%04d.FIL", slot];
}

static NSURL *local_url(NSString *name)
{
	return [[NSURL fileURLWithPath:@(cdflag ? cdpath : "") isDirectory:YES] URLByAppendingPathComponent:name];
}

static NSURL *remote_url(NSString *name)
{
	return [remote_folder URLByAppendingPathComponent:name];
}

// Returns the URL of a pilot's base file, which stores the contents that the
// local and remote files had when they last agreed.
static NSURL *base_url(NSString *name)
{
	return local_url([name stringByAppendingString:@".synced"]);
}

// Returns whether `file` is empty or has the size of a pilot and a whole
// number of objects. The game reads a pilot file without checking it, so the
// sync leaves a file of any other size alone.
static bool pilot_size_valid(NSData *file)
{
	return file.length == 0 || (file.length >= sizeof(PLAYEROBJ) && (file.length - sizeof(PLAYEROBJ)) % OBJECT_SIZE == 0);
}

// Reads a file in the iCloud Drive folder through a file coordinator, because
// the system may be writing the file at the same time.
static NSData *read_remote(NSURL *url)
{
	__block NSData *data = nil;
	NSFileCoordinator *const coordinator = [[NSFileCoordinator alloc] initWithFilePresenter:nil];
	[coordinator coordinateReadingItemAtURL:url
	                                options:NSFileCoordinatorReadingWithoutChanges
	                                  error:NULL
	                             byAccessor:^(NSURL *actual) {
		data = [NSData dataWithContentsOfURL:actual];
	}];
	return data;
}

// Writes a file in the iCloud Drive folder. `replaced` is the contents that
// the caller read from the file, or nil if there was no file. If the system
// has changed the file since that read, this function returns false without
// writing, so that the app never overwrites a version that it hasn't read.
static bool write_remote(NSURL *url, NSData *data, NSData *replaced)
{
	__block bool written = false;
	NSFileCoordinator *const coordinator = [[NSFileCoordinator alloc] initWithFilePresenter:nil];
	[coordinator coordinateWritingItemAtURL:url
	                                options:0
	                                  error:NULL
	                             byAccessor:^(NSURL *actual) {
		NSData *const current = [NSData dataWithContentsOfURL:actual];
		if (current == replaced || [current isEqualToData:replaced])
			written = [data writeToURL:actual atomically:YES];
	}];
	return written;
}

// Writes a replaced pilot file to the iCloud Drive folder under a name that
// includes `date`. The player can give that file the name of a free pilot
// file to get the pilot back.
static bool keep_copy(NSData *data, NSString *name, NSDate *date)
{
	NSDateFormatter *const formatter = [[NSDateFormatter alloc] init];
	formatter.locale = [NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"];
	formatter.dateFormat = @"yyyy-MM-dd HH.mm.ss";

	NSString *const copy_name = [NSString stringWithFormat:@"%@ (replaced %@).FIL",
	                             name.stringByDeletingPathExtension, [formatter stringFromDate:date]];
	const bool kept = write_remote(remote_url(copy_name), data, nil);

	SDL_Log("saves: %s a replaced pilot file as \"%s\"", kept ? "kept" : "couldn't keep", copy_name.UTF8String);
	return kept;
}

// When two devices upload different files, the system picks one as the remote
// file and stores the others as conflict versions. This function saves each
// conflict version as a file of its own and then marks the conflict as
// resolved.
static void keep_conflict_versions(NSString *name)
{
	NSURL *const url = remote_url(name);
	NSArray<NSFileVersion *> *const versions = [NSFileVersion unresolvedConflictVersionsOfItemAtURL:url];
	if (versions.count == 0)
		return;

	bool all_kept = true;
	for (NSFileVersion *version in versions)
	{
		NSData *const data = read_remote(version.URL);

		// The conflict version of a deleted pilot is empty, so the loop
		// resolves it without saving a copy.
		if (data != nil && (data.length == 0 || keep_copy(data, name, version.modificationDate ?: [NSDate date])))
			version.resolved = YES;
		else
			all_kept = false;
	}

	if (all_kept)
		[NSFileVersion removeOtherVersionsOfItemAtURL:url error:NULL];
}

// Returns whether the query's listing of the iCloud Drive folder has a file
// with this name.
static bool listed(NSString *name)
{
	for (NSMetadataItem *item in query.results)
		if ([[item valueForAttribute:NSMetadataItemFSNameKey] isEqual:name])
			return true;
	return false;
}

static RemoteState remote_state(NSString *name)
{
	NSURL *const url = remote_url(name);

	if ([NSFileManager.defaultManager fileExistsAtPath:url.path])
	{
		NSString *status = nil;
		[url getResourceValue:&status forKey:NSURLUbiquitousItemDownloadingStatusKey error:NULL];
		if ([status isEqualToString:NSURLUbiquitousItemDownloadingStatusCurrent])
			return REMOTE_PRESENT;
	}
	else if (!listed(name))
	{
		// Until EMPTY_LISTING_GRACE passes, an unlisted file may still arrive
		// in the server's listing.
		const bool settled = listed_at != nil && -listed_at.timeIntervalSinceNow >= EMPTY_LISTING_GRACE;
		return settled ? REMOTE_ABSENT : REMOTE_NOT_DOWNLOADED;
	}

	// The file is listed, but its newest contents aren't on this device yet.
	// Start the download. The query reports when it finishes.
	[NSFileManager.defaultManager startDownloadingUbiquitousItemAtURL:url error:NULL];
	return REMOTE_NOT_DOWNLOADED;
}

static SyncData sync_data(NSData *data)
{
	const SyncData result = { data.bytes, data.length };
	return result;
}

// Brings one pilot's local and remote files into agreement.
static void sync_pilot(NSString *name)
{
	keep_conflict_versions(name);

	// When the player deletes a pilot, the game removes its local file. The
	// sync treats a missing local file as an empty file.
	NSData *const local = [NSData dataWithContentsOfURL:local_url(name)] ?: [NSData data];
	NSData *const base = [NSData dataWithContentsOfURL:base_url(name)];

	const RemoteState state = remote_state(name);
	NSData *const remote = state == REMOTE_PRESENT ? read_remote(remote_url(name)) : nil;
	if (state == REMOTE_PRESENT && remote == nil)
	{
		SDL_Log("saves: couldn't read %s in iCloud Drive", name.UTF8String);
		return;
	}

	if (!pilot_size_valid(local) || (remote != nil && !pilot_size_valid(remote)))
	{
		SDL_Log("saves: skipped %s, wrong size for a pilot file: %lu bytes on this device, %lu bytes in iCloud Drive",
		        name.UTF8String, (unsigned long)local.length, (unsigned long)remote.length);
		return;
	}

	const SyncData base_data = sync_data(base);
	const SyncAction action = sync_decide(sync_data(local), state, sync_data(remote), base != nil ? &base_data : NULL);

	switch (action)
	{
	case SYNC_NOTHING:
		// If the files agree, record their contents as the base.
		if (remote != nil && [local isEqualToData:remote] && ![local isEqualToData:base])
			[local writeToURL:base_url(name) atomically:YES];
		return;

	case SYNC_PUSH:
		if (write_remote(remote_url(name), local, remote))
		{
			[local writeToURL:base_url(name) atomically:YES];
			SDL_Log("saves: copied %s to iCloud Drive (%lu bytes)", name.UTF8String, (unsigned long)local.length);
		}
		else
		{
			SDL_Log("saves: couldn't write %s in iCloud Drive", name.UTF8String);
		}
		return;

	case SYNC_CONFLICT:
		// Both files changed. The remote file stays, because other devices
		// may already have it, and keep_copy saves the local file beside it
		// under another name.
		if (!keep_copy(local, name, [NSDate date]))
			return;
		// fall through
	case SYNC_PULL:
	{
		const bool replaced = remote.length > 0
			? [remote writeToURL:local_url(name) atomically:YES]
			: [NSFileManager.defaultManager removeItemAtURL:local_url(name) error:NULL] || local.length == 0;
		if (!replaced)
		{
			SDL_Log("saves: couldn't replace %s on this device", name.UTF8String);
			return;
		}

		[remote writeToURL:base_url(name) atomically:YES];
		SDL_Log("saves: copied %s from iCloud Drive to this device (%lu bytes)", name.UTF8String, (unsigned long)remote.length);
		return;
	}
	}
}

void ios_saves_sync(void)
{
	if (remote_folder == nil)
		return;

	for (int slot = 0; slot < MAX_SAVE; ++slot)
		sync_pilot(pilot_name(slot));
}

// Gets the app's iCloud Drive folder from the system. Apple's documentation
// says to make this call off the main thread, because the first call can take
// a while. If the call takes longer than 3 seconds, this function returns nil,
// and the pilots stay on this device until the next launch.
static NSURL *find_remote_folder(void)
{
	__block NSURL *container = nil;
	dispatch_semaphore_t answered = dispatch_semaphore_create(0);

	dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
		container = [NSFileManager.defaultManager URLForUbiquityContainerIdentifier:nil];
		dispatch_semaphore_signal(answered);
	});

	if (dispatch_semaphore_wait(answered, dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC)) != 0 || container == nil)
		return nil;

	NSURL *const folder = [container URLByAppendingPathComponent:@"Documents" isDirectory:YES];
	if (![NSFileManager.defaultManager createDirectoryAtURL:folder withIntermediateDirectories:YES attributes:nil error:NULL])
		return nil;
	return folder;
}

// Returns whether another device changed any pilot's remote file. A changed
// remote file differs from its base.
static bool remote_changed(void)
{
	for (int slot = 0; slot < MAX_SAVE; ++slot)
	{
		NSString *const name = pilot_name(slot);
		NSData *const remote = read_remote(remote_url(name));
		NSData *const base = [NSData dataWithContentsOfURL:base_url(name)];

		if (remote != base && ![remote isEqualToData:base])
			return true;
	}

	return false;
}

void ios_saves_start(void)
{
	remote_folder = find_remote_folder();
	if (remote_folder == nil)
	{
		SDL_Log("saves: iCloud Drive isn't available, so pilots stay on this device");
		return;
	}

	// The game lists its pilots after this call, so it reads the local files
	// as this sync leaves them.
	ios_saves_sync();

	query = [[NSMetadataQuery alloc] init];
	query.searchScopes = @[ NSMetadataQueryUbiquitousDocumentsScope ];
	query.predicate = [NSPredicate predicateWithFormat:@"%K LIKE %@", NSMetadataItemFSNameKey, @"CHAR*.FIL"];

	// The main thread's run loop delivers these notifications while the game
	// reads its events.
	NSNotificationCenter *const center = NSNotificationCenter.defaultCenter;
	[center addObserverForName:NSMetadataQueryDidFinishGatheringNotification object:query queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
		listed_at = [NSDate date];
		ios_saves_sync();

		// Sync again when EMPTY_LISTING_GRACE is over, because the query sends
		// a notification only when the folder changes.
		dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)((EMPTY_LISTING_GRACE + 1) * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
			ios_saves_sync();
		});
	}];
	[center addObserverForName:NSMetadataQueryDidUpdateNotification object:query queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
		// The query also reports this app's own uploads, often while a level
		// is running. Only a remote file that differs from its base needs a
		// sync. A background thread compares the two, because reading the
		// remote files on the main thread could delay a frame.
		dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
			if (remote_changed())
				dispatch_async(dispatch_get_main_queue(), ^{
					ios_saves_sync();
				});
		});
	}];

	[query startQuery];
}
