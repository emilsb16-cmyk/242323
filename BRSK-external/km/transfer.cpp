// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "transfer.hpp"
#include "driverapi.hpp"
#include "processops.hpp"

static bool userRangeOk(unsigned long long address, unsigned long long size)
{
    const unsigned long long userLimit = 0x0000800000000000ull;
    if (!address || !size) return false;
    if (address >= userLimit) return false;
    if (size > (userLimit - address)) return false;
    return true;
}

NTSTATUS readMemory(shm::Msg* msg, unsigned char* buffer)
{
    if (msg->size == 0 || msg->size > shm::maxIo ||
        !userRangeOk(msg->address, msg->size))
        return STATUS_INVALID_PARAMETER;

    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    SIZE_T done = 0;
    status = mmCopyVirtualMemory(
        process, (PVOID)(ULONG_PTR)msg->address,
        ioGetCurrentProcess(), buffer,
        (SIZE_T)msg->size, KernelMode, &done);

    obfDereferenceObject(process);
    msg->totalBytes = (unsigned int)done;
    return status;
}

NTSTATUS writeMemory(shm::Msg* msg, unsigned char* buffer)
{
    if (msg->size == 0 || msg->size > shm::maxIo ||
        !userRangeOk(msg->address, msg->size))
        return STATUS_INVALID_PARAMETER;

    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    SIZE_T done = 0;
    status = mmCopyVirtualMemory(
        ioGetCurrentProcess(), buffer,
        process, (PVOID)(ULONG_PTR)msg->address,
        (SIZE_T)msg->size, KernelMode, &done);

    obfDereferenceObject(process);
    msg->totalBytes = (unsigned int)done;
    return status;
}

NTSTATUS batchRead(shm::Msg* msg, unsigned char* buffer)
{
    if (msg->count == 0 || msg->count > shm::maxBatch)
        return STATUS_INVALID_PARAMETER;

    shm::BatchEntry entries[shm::maxBatch];
    RtlCopyMemory(entries, buffer, (SIZE_T)msg->count * sizeof(shm::BatchEntry));

    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    unsigned long long offset = 0;
    for (unsigned int i = 0; i < msg->count; ++i) {
        const shm::BatchEntry& entry = entries[i];

        if (!entry.size || entry.size > 0x1000 ||
            !userRangeOk(entry.address, entry.size) ||
            offset + entry.size > shm::payloadSize)
            break;

        SIZE_T done = 0;
        status = mmCopyVirtualMemory(
            process, (PVOID)(ULONG_PTR)entry.address,
            ioGetCurrentProcess(), buffer + offset,
            (SIZE_T)entry.size, KernelMode, &done);

        if (!NT_SUCCESS(status) || done != entry.size)
            break;

        offset += entry.size;
    }

    obfDereferenceObject(process);
    msg->totalBytes = (unsigned int)offset;
    return STATUS_SUCCESS;
}

NTSTATUS queryWritable(shm::Msg* msg)
{
    const unsigned long long size = msg->size > 16 ? 16 : msg->size;
    if (!size || !userRangeOk(msg->address, size))
        return STATUS_INVALID_PARAMETER;

    PEPROCESS process = NULL;
    NTSTATUS status = openProcess(msg->pid, &process);
    if (!NT_SUCCESS(status)) return status;

    unsigned char probe[16];
    SIZE_T done = 0;

    status = mmCopyVirtualMemory(
        process, (PVOID)(ULONG_PTR)msg->address,
        ioGetCurrentProcess(), probe,
        (SIZE_T)size, KernelMode, &done);

    if (NT_SUCCESS(status) && done == size) {
        status = mmCopyVirtualMemory(
            ioGetCurrentProcess(), probe,
            process, (PVOID)(ULONG_PTR)msg->address,
            (SIZE_T)size, KernelMode, &done);
    }

    obfDereferenceObject(process);
    return status;
}
