// Decides how to bring a pilot file and its copy in iCloud Drive, the remote
// file, into agreement. saves.mm performs the action that sync_decide
// returns.

#ifndef SAVESYNC_H
#define SAVESYNC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// The contents of a file. A pilot file that doesn't exist has size 0. The
// remote file of a deleted pilot also has size 0. It stays in iCloud Drive as
// an empty file, so a remote file that doesn't exist always means that no
// device has uploaded the pilot.
typedef struct
{
	const void *bytes;
	size_t size;
} SyncData;

// The state of the remote file.
typedef enum
{
	REMOTE_ABSENT,          // there's no file
	REMOTE_NOT_DOWNLOADED,  // there's a file, but its contents aren't on this device yet
	REMOTE_PRESENT,
} RemoteState;

typedef enum
{
	SYNC_NOTHING,
	SYNC_PULL,      // replace the local file with the remote file, or delete it if the remote file is empty
	SYNC_PUSH,      // replace the remote file with the local file, or with an empty file if there's no local file
	SYNC_CONFLICT,  // both changed: keep the local file beside the remote one, then pull
} SyncAction;

// Returns the action that brings the local and remote files into agreement.
// The base is the contents that the two files had when they last agreed, or
// NULL if they never did. A file that still equals the base is unchanged, so
// the other file replaces it. The function reads `remote` only when `state`
// is REMOTE_PRESENT.
SyncAction sync_decide(SyncData local, RemoteState state, SyncData remote, const SyncData *base);

#ifdef __cplusplus
}
#endif

#endif // SAVESYNC_H
