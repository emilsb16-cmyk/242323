// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <ntifs.h>

NTSTATUS createChannel();
void closeChannel();
void NTAPI channelWorker(PVOID);
