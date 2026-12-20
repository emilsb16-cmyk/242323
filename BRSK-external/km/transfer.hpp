// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <ntifs.h>
#include "../driver/shmproto.h"

NTSTATUS readMemory(shm::Msg* msg, unsigned char* buffer);
NTSTATUS writeMemory(shm::Msg* msg, unsigned char* buffer);
NTSTATUS batchRead(shm::Msg* msg, unsigned char* buffer);
NTSTATUS queryWritable(shm::Msg* msg);
