// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "channel.hpp"
#include "driverapi.hpp"
#include "state.hpp"
#include "dispatcher.hpp"
#include "imagehide.hpp"

NTSTATUS createChannel()
{
    SECURITY_DESCRIPTOR descriptor;
    NTSTATUS status = rtlCreateSecurityDescriptor(&descriptor, SECURITY_DESCRIPTOR_REVISION);
    if (!NT_SUCCESS(status)) return status;

    status = rtlSetDaclSecurityDescriptor(&descriptor, TRUE, NULL, FALSE);
    if (!NT_SUCCESS(status)) return status;

    wchar_t sectionName[shm::nameCapacity];
    wchar_t requestName[shm::nameCapacity];
    wchar_t responseName[shm::nameCapacity];

    shm::buildName(sectionName, shm::Object::section);
    shm::buildName(requestName, shm::Object::request);
    shm::buildName(responseName, shm::Object::response);

    UNICODE_STRING name;
    OBJECT_ATTRIBUTES attributes;
    LARGE_INTEGER size;
    size.QuadPart = shm::pageSize;

    rtlInitUnicodeString(&name, sectionName);
    InitializeObjectAttributes(&attributes, &name,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, &descriptor);

    status = zwCreateSection(&sectionHandle, SECTION_ALL_ACCESS, &attributes, &size,
                             PAGE_READWRITE, SEC_COMMIT, NULL);
    if (!NT_SUCCESS(status)) {
        sectionHandle = NULL;
        return status;
    }

    rtlInitUnicodeString(&name, requestName);
    InitializeObjectAttributes(&attributes, &name,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, &descriptor);

    status = zwCreateEvent(&requestEvent, EVENT_ALL_ACCESS, &attributes,
                           SynchronizationEvent, FALSE);
    if (!NT_SUCCESS(status)) {
        requestEvent = NULL;
        closeChannel();
        return status;
    }

    rtlInitUnicodeString(&name, responseName);
    InitializeObjectAttributes(&attributes, &name,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, &descriptor);

    status = zwCreateEvent(&responseEvent, EVENT_ALL_ACCESS, &attributes,
                           SynchronizationEvent, FALSE);
    if (!NT_SUCCESS(status)) {
        responseEvent = NULL;
        closeChannel();
        return status;
    }

    RtlZeroMemory(sectionName, sizeof(sectionName));
    RtlZeroMemory(requestName, sizeof(requestName));
    RtlZeroMemory(responseName, sizeof(responseName));

    PVOID sectionObject = NULL;
    status = obReferenceObjectByHandle(sectionHandle, SECTION_ALL_ACCESS, NULL,
                                       KernelMode, &sectionObject, NULL);
    if (!NT_SUCCESS(status)) {
        closeChannel();
        return status;
    }

    SIZE_T viewSize = 0;
    status = mmMapViewInSystemSpace(sectionObject, &sharedPage, &viewSize);
    obfDereferenceObject(sectionObject);

    if (!NT_SUCCESS(status)) {
        sharedPage = NULL;
        closeChannel();
        return status;
    }
    if (viewSize < shm::pageSize) {
        closeChannel();
        return STATUS_INVALID_VIEW_SIZE;
    }

    RtlZeroMemory(sharedPage, shm::pageSize);
    shm::Msg* header = (shm::Msg*)sharedPage;
    header->buildId = shm::buildId;
    header->magic = shm::magic;

    hideImage();

    return STATUS_SUCCESS;
}

void closeChannel()
{
    if (sharedPage) {
        mmUnmapViewInSystemSpace(sharedPage);
        sharedPage = NULL;
    }
    if (responseEvent) {
        zwClose(responseEvent);
        responseEvent = NULL;
    }
    if (requestEvent) {
        zwClose(requestEvent);
        requestEvent = NULL;
    }
    if (sectionHandle) {
        zwClose(sectionHandle);
        sectionHandle = NULL;
    }
}

void NTAPI channelWorker(PVOID)
{
    NTSTATUS status = createChannel();
    initStatus = status;
    keSetEvent(&initDone, IO_NO_INCREMENT, FALSE);

    if (!NT_SUCCESS(status)) {
        closeChannel();
        psTerminateSystemThread(status);
    }

    for (;;) {
        status = zwWaitForSingleObject(requestEvent, FALSE, NULL);
        if (!NT_SUCCESS(status)) {
            if (status == STATUS_TIMEOUT) continue;
            break;
        }

        shm::Msg* msg = (shm::Msg*)sharedPage;
        if (msg && msg->magic == shm::magic) {
            msg->result = (unsigned long long)dispatch(msg);
            msg->magic = shm::magic;
        } else if (msg) {
            msg->result = (unsigned long long)STATUS_INVALID_PARAMETER;
        }

        if (responseEvent) zwSetEvent(responseEvent, NULL);
    }

    closeChannel();
    psTerminateSystemThread(STATUS_SUCCESS);
}
