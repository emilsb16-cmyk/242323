// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <ntifs.h>
#include "../driver/shmproto.h"

NTSTATUS openProcess(unsigned int pid, PEPROCESS* out);
NTSTATUS getBase(shm::Msg* msg);
NTSTATUS getPeb(shm::Msg* msg);
NTSTATUS getCr3(shm::Msg* msg);
