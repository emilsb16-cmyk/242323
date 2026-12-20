// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "dispatcher.hpp"
#include "processops.hpp"
#include "transfer.hpp"
#include "state.hpp"

static NTSTATUS verify(shm::Msg* msg, unsigned char* buffer)
{
    unsigned int* caps = (unsigned int*)buffer;

    RtlZeroMemory(buffer, 27 * sizeof(unsigned int));
    caps[0] = 0;
    caps[1] = 0;
    caps[2] = 0;
    caps[3] = shm::buildId;
    caps[4] = 1;
    caps[5] = 0;

    msg->totalBytes = 27 * sizeof(unsigned int);
    return STATUS_SUCCESS;
}

NTSTATUS dispatch(shm::Msg* msg)
{
    unsigned char* buffer = (unsigned char*)sharedPage + shm::payloadOffset;

    if (msg->magic != shm::magic) return STATUS_INVALID_PARAMETER;

    if (msg->cmd != (unsigned int)shm::Cmd::verify && msg->buildId != shm::buildId)
        return STATUS_REVISION_MISMATCH;

    switch ((shm::Cmd)msg->cmd) {
    case shm::Cmd::verify:
        return verify(msg, buffer);
    case shm::Cmd::read:
        return readMemory(msg, buffer);
    case shm::Cmd::write:
        return writeMemory(msg, buffer);
    case shm::Cmd::batch:
        return batchRead(msg, buffer);
    case shm::Cmd::getBase:
        return getBase(msg);
    case shm::Cmd::getPeb:
        return getPeb(msg);
    case shm::Cmd::getCr3:
        return getCr3(msg);
    case shm::Cmd::queryWritable:
        return queryWritable(msg);
    default:
        return STATUS_NOT_IMPLEMENTED;
    }
}
