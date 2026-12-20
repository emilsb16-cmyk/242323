// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "driverapi.hpp"

fnRtlCreateSecurityDescriptor rtlCreateSecurityDescriptor = NULL;
fnRtlSetDaclSecurityDescriptor rtlSetDaclSecurityDescriptor = NULL;
fnRtlInitUnicodeString rtlInitUnicodeString = NULL;
fnPsCreateSystemThread psCreateSystemThread = NULL;
fnPsTerminateSystemThread psTerminateSystemThread = NULL;
fnIoGetCurrentProcess ioGetCurrentProcess = NULL;
fnObReferenceObjectByHandle obReferenceObjectByHandle = NULL;
fnObfDereferenceObject obfDereferenceObject = NULL;
fnZwClose zwClose = NULL;
fnZwCreateSection zwCreateSection = NULL;
fnMmMapViewInSystemSpace mmMapViewInSystemSpace = NULL;
fnMmUnmapViewInSystemSpace mmUnmapViewInSystemSpace = NULL;
fnPsLookupProcessByProcessId psLookupProcessByProcessId = NULL;
fnZwCreateEvent zwCreateEvent = NULL;
fnZwWaitForSingleObject zwWaitForSingleObject = NULL;
fnZwSetEvent zwSetEvent = NULL;
fnPsGetProcessPeb psGetProcessPeb = NULL;
fnPsGetProcessSectionBaseAddress psGetProcessSectionBaseAddress = NULL;
fnMmCopyVirtualMemory mmCopyVirtualMemory = NULL;
fnMmIsAddressValid mmIsAddressValid = NULL;
fnKeSetEvent keSetEvent = NULL;
fnKeWaitForSingleObject keWaitForSingleObject = NULL;

template<int N, unsigned int K>
struct encName {
    char data[N];

    constexpr encName(const char (&text)[N]) : data{} {
        for (int i = 0; i < N; ++i)
            data[i] = (char)(text[i] ^ (char)(K + i * 7));
    }

    void decode(char* out) const {
        for (int i = 0; i < N; ++i)
            out[i] = (char)(data[i] ^ (char)(K + i * 7));
    }
};

static void* lookupName(const char* name)
{
    wchar_t wide[64];
    unsigned int at = 0;

    while (name[at] && at < 63) {
        wide[at] = (wchar_t)(unsigned char)name[at];
        ++at;
    }
    wide[at] = 0;

    UNICODE_STRING text;
    text.Buffer = wide;
    text.Length = (USHORT)(at * sizeof(wchar_t));
    text.MaximumLength = text.Length;

    return MmGetSystemRoutineAddress(&text);
}

#define RESOLVE(slot, name) \
    do { \
        static constexpr encName<sizeof(name), 0x3C> encoded(name); \
        char plain[sizeof(name)]; \
        encoded.decode(plain); \
        slot = (decltype(slot))lookupName(plain); \
        if (!slot) ++missing; \
        for (unsigned int i = 0; i < sizeof(plain); ++i) plain[i] = 0; \
    } while (0)

bool resolveAll()
{
    int missing = 0;

    RESOLVE(mmIsAddressValid, "MmIsAddressValid");
    RESOLVE(rtlCreateSecurityDescriptor, "RtlCreateSecurityDescriptor");
    RESOLVE(rtlSetDaclSecurityDescriptor, "RtlSetDaclSecurityDescriptor");
    RESOLVE(rtlInitUnicodeString, "RtlInitUnicodeString");
    RESOLVE(psCreateSystemThread, "PsCreateSystemThread");
    RESOLVE(psTerminateSystemThread, "PsTerminateSystemThread");
    RESOLVE(ioGetCurrentProcess, "IoGetCurrentProcess");
    RESOLVE(obReferenceObjectByHandle, "ObReferenceObjectByHandle");
    RESOLVE(obfDereferenceObject, "ObfDereferenceObject");
    RESOLVE(zwClose, "ZwClose");
    RESOLVE(zwCreateSection, "ZwCreateSection");
    RESOLVE(mmMapViewInSystemSpace, "MmMapViewInSystemSpace");
    RESOLVE(mmUnmapViewInSystemSpace, "MmUnmapViewInSystemSpace");
    RESOLVE(psLookupProcessByProcessId, "PsLookupProcessByProcessId");
    RESOLVE(zwCreateEvent, "ZwCreateEvent");
    RESOLVE(zwWaitForSingleObject, "ZwWaitForSingleObject");
    RESOLVE(zwSetEvent, "ZwSetEvent");
    RESOLVE(psGetProcessPeb, "PsGetProcessPeb");
    RESOLVE(psGetProcessSectionBaseAddress, "PsGetProcessSectionBaseAddress");
    RESOLVE(mmCopyVirtualMemory, "MmCopyVirtualMemory");
    RESOLVE(keSetEvent, "KeSetEvent");
    RESOLVE(keWaitForSingleObject, "KeWaitForSingleObject");

    return missing == 0;
}
