// Checks savesync.c. Build and run on any machine:
//   cc -o /tmp/savesync_test ios/savesync.c ios/savesync_test.c && /tmp/savesync_test

#include "savesync.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static SyncData data(const char *contents)
{
	const SyncData result = { contents, strlen(contents) };
	return result;
}

// Calls sync_decide with each file's contents given as a string. "" is a
// local file that doesn't exist or the remote file of a deleted pilot. A NULL
// `remote` is a remote file that doesn't exist, and a NULL `base` is a base
// that doesn't exist.
static SyncAction decide(const char *local, const char *remote, const char *base)
{
	const SyncData base_data = data(base != NULL ? base : "");

	return sync_decide(data(local),
	                   remote != NULL ? REMOTE_PRESENT : REMOTE_ABSENT,
	                   data(remote != NULL ? remote : ""),
	                   base != NULL ? &base_data : NULL);
}

int main(void)
{
	// The first device syncs with an empty iCloud Drive folder.
	assert(decide("a", NULL, NULL) == SYNC_PUSH);
	assert(decide("", NULL, NULL) == SYNC_NOTHING);

	// Someone removed the remote file in the Files app. The sync uploads the
	// pilot again.
	assert(decide("a", NULL, "a") == SYNC_PUSH);

	// The sync waits for a remote file that hasn't been downloaded.
	assert(sync_decide(data("a"), REMOTE_NOT_DOWNLOADED, data(""), NULL) == SYNC_NOTHING);

	// A new device with no pilots copies the file from iCloud Drive.
	assert(decide("", "a", NULL) == SYNC_PULL);

	// The files agree.
	assert(decide("a", "a", "a") == SYNC_NOTHING);
	assert(decide("a", "a", NULL) == SYNC_NOTHING);
	assert(decide("", "", NULL) == SYNC_NOTHING);

	// Only this device changed the pilot.
	assert(decide("b", "a", "a") == SYNC_PUSH);

	// Only another device changed the pilot.
	assert(decide("a", "b", "a") == SYNC_PULL);

	// This device deleted the pilot, so the sync uploads an empty file.
	assert(decide("", "a", "a") == SYNC_PUSH);

	// Another device deleted the pilot, so this device deletes it too.
	assert(decide("a", "", "a") == SYNC_PULL);

	// This device saved a new pilot in the slot of a deleted one.
	assert(decide("b", "", "") == SYNC_PUSH);

	// Another device saved a new pilot in the slot of a deleted one.
	assert(decide("", "b", "") == SYNC_PULL);

	// This device deleted the pilot and another device changed it. This
	// device downloads the changed pilot.
	assert(decide("", "b", "a") == SYNC_PULL);

	// Another device deleted the pilot and this device changed it. The
	// changed pilot stays.
	assert(decide("b", "", "a") == SYNC_PUSH);

	// Both devices changed the pilot.
	assert(decide("b", "c", "a") == SYNC_CONFLICT);

	// A device that already has a pilot in the slot finds another device's
	// pilot in iCloud Drive.
	assert(decide("a", "b", NULL) == SYNC_CONFLICT);

	printf("savesync: ok\n");
	return 0;
}
