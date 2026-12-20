// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <ntifs.h>

struct mappedEntry {
    struct {
        unsigned long long allocatePages;
        unsigned long long freePages;
        unsigned long long pfnDatabase;
        unsigned long long buddy;
    } pdb;

    struct {
        unsigned long long activeLinks;
        unsigned long long directoryTableBase;
        unsigned long long uniquePid;
        unsigned long long activeThreads;
        unsigned long long pfnSize;
        unsigned long long pfnPte;
    } offsets;

    unsigned long long imageBase;
    unsigned long long imageSize;
    unsigned long long ntosBase;
    unsigned long long status;
};

extern HANDLE sectionHandle;
extern HANDLE requestEvent;
extern HANDLE responseEvent;
extern KEVENT initDone;
extern NTSTATUS initStatus;
extern PVOID sharedPage;
extern unsigned long long imageBase;
extern unsigned long long imageSize;
extern unsigned long long directoryTableOffset;
