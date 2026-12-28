#include "savesync.h"

#include <stdbool.h>
#include <string.h>

static bool same(SyncData a, SyncData b)
{
	return a.size == b.size && (a.size == 0 || memcmp(a.bytes, b.bytes, a.size) == 0);
}

SyncAction sync_decide(SyncData local, RemoteState state, SyncData remote, const SyncData *base)
{
	switch (state)
	{
	case REMOTE_NOT_DOWNLOADED:
		// The remote file's contents are unknown, so both files stay as they
		// are until the download finishes.
		return SYNC_NOTHING;

	case REMOTE_ABSENT:
		return local.size > 0 ? SYNC_PUSH : SYNC_NOTHING;

	case REMOTE_PRESENT:
		break;
	}

	if (same(local, remote))
		return SYNC_NOTHING;

	if (base != NULL && same(local, *base))
		return SYNC_PULL;
	if (base != NULL && same(remote, *base))
		return SYNC_PUSH;

	// Both files changed, or they never agreed, as when a device that already
	// has pilots finds another device's files in iCloud Drive.

	// This device doesn't have the pilot, so it copies the remote one.
	if (local.size == 0)
		return SYNC_PULL;

	// Another device deleted the pilot, and this device changed it. The
	// changed pilot stays.
	if (remote.size == 0)
		return SYNC_PUSH;

	return SYNC_CONFLICT;
}
