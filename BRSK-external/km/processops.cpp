// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "processops.hpp"
#include "driverapi.hpp"
#include "state.hpp"

NTSTATUS openProcess(unsigned int pid, PEPROCESS* out)
{
    if (!pid || !out) return STATUS_INVALID_PARAMETER;
    return psLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, out);
}

NTSTATUS getBase(shm::Msg* msg)
{
    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    PVOID base = psGetProcessSectionBaseAddress(process);
    if (!base) {
        PPEB peb = psGetProcessPeb(process);
        if (peb) {
            SIZE_T done = 0;
            mmCopyVirtualMemory(
                process, (PUCHAR)peb + 0x10, ioGetCurrentProcess(),
                &base, sizeof(base), KernelMode, &done);
        }
    }

    obfDereferenceObject(process);
    msg->baseOut = (unsigned long long)(ULONG_PTR)base;
    return base ? STATUS_SUCCESS : STATUS_NOT_FOUND;
}

NTSTATUS getPeb(shm::Msg* msg)
{
    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    PPEB peb = psGetProcessPeb(process);
    obfDereferenceObject(process);

    msg->baseOut = (unsigned long long)(ULONG_PTR)peb;
    return peb ? STATUS_SUCCESS : STATUS_NOT_FOUND;
}

NTSTATUS getCr3(shm::Msg* msg)
{
    if (!directoryTableOffset) return STATUS_NOT_SUPPORTED;

    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    unsigned long long table = *(unsigned long long*)((unsigned char*)process + directoryTableOffset);
    obfDereferenceObject(process);

    table &= 0x000FFFFFFFFFF000ull;
    msg->cr3Out = table;
    return table ? STATUS_SUCCESS : STATUS_NOT_FOUND;
}
