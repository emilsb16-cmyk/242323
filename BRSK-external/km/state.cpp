// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "state.hpp"

HANDLE sectionHandle = NULL;
HANDLE requestEvent = NULL;
HANDLE responseEvent = NULL;
KEVENT initDone;
NTSTATUS initStatus = STATUS_PENDING;
PVOID sharedPage = NULL;
unsigned long long imageBase = 0;
unsigned long long imageSize = 0;
unsigned long long directoryTableOffset = 0;
