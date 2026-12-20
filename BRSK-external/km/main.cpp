// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include <ntifs.h>
#include <ntddk.h>
#include <intrin.h>

#include "../driver/shmproto.h"
#include "state.hpp"
#include "driverapi.hpp"
#include "channel.hpp"

#pragma function(memset)
extern "C" void* __cdecl memset(void* dst, int value, SIZE_T count)
{
    __stosb((unsigned char*)dst, (unsigned char)value, count);
    return dst;
}

static PVOID volatile workerEntry = (PVOID)&channelWorker;

static mappedEntry* detectEntry(PVOID driverObject)
{
    if (!driverObject || !mmIsAddressValid) return NULL;
    if (!mmIsAddressValid(driverObject)) return NULL;

    mappedEntry* entry = (mappedEntry*)driverObject;
    if (entry->pdb.allocatePages < 0xFFFF000000000000ull) return NULL;
    if (entry->pdb.freePages < 0xFFFF000000000000ull) return NULL;
    if (entry->pdb.pfnDatabase < 0xFFFF000000000000ull) return NULL;
    if (entry->offsets.activeLinks < 0x100 || entry->offsets.activeLinks > 0x10000) return NULL;
    if (entry->offsets.directoryTableBase < 0x18 ||
        entry->offsets.directoryTableBase > 0x10000) return NULL;
    if (entry->offsets.uniquePid < 0x100 || entry->offsets.uniquePid > 0x10000) return NULL;
    if (entry->offsets.activeThreads < 0x100 || entry->offsets.activeThreads > 0x10000) return NULL;
    if (entry->imageBase < 0xFFFF000000000000ull) return NULL;
    if (entry->imageSize < 0x1000 || entry->imageSize > 0x2000000) return NULL;
    if (entry->ntosBase < 0xFFFF000000000000ull) return NULL;

    return entry;
}

extern "C" NTSTATUS DriverEntry(PVOID driverObject, PVOID registryPath)
{
    UNREFERENCED_PARAMETER(registryPath);

    if (!resolveAll()) {
        mappedEntry* failed = detectEntry(driverObject);
        if (failed) {
            failed->status = 3;
            return (NTSTATUS)0;
        }
        return STATUS_UNSUCCESSFUL;
    }

    mappedEntry* entry = detectEntry(driverObject);
    if (entry) {
        imageBase = entry->imageBase;
        imageSize = entry->imageSize;
        if (entry->offsets.directoryTableBase)
            directoryTableOffset = entry->offsets.directoryTableBase;
    }

    KeInitializeEvent(&initDone, NotificationEvent, FALSE);
    initStatus = STATUS_PENDING;

    HANDLE thread = NULL;
    NTSTATUS status = psCreateSystemThread(&thread, THREAD_ALL_ACCESS, NULL, NULL, NULL,
                                           (PKSTART_ROUTINE)workerEntry, NULL);
    if (!NT_SUCCESS(status)) {
        if (entry) {
            entry->status = 12;
            return (NTSTATUS)0;
        }
        return status;
    }

    zwClose(thread);

    LARGE_INTEGER timeout;
    timeout.QuadPart = -2000000LL;
    status = keWaitForSingleObject(&initDone, Executive, KernelMode, FALSE, &timeout);

    if (status == STATUS_TIMEOUT) {
        if (entry) {
            entry->status = 0xFFFFFFFFull;
            return (NTSTATUS)0;
        }
        return STATUS_IO_TIMEOUT;
    }
    if (!NT_SUCCESS(status)) {
        if (entry) {
            entry->status = 0x80000000ull | (unsigned int)status;
            return (NTSTATUS)0;
        }
        return status;
    }
    if (!NT_SUCCESS(initStatus)) {
        if (entry) {
            entry->status = 0x80000000ull | (unsigned int)initStatus;
            return (NTSTATUS)0;
        }
        return initStatus;
    }

    return entry ? (NTSTATUS)1 : STATUS_SUCCESS;
}
