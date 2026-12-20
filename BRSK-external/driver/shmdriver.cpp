// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include "shmdriver.hpp"

#include <cstdio>
#include <cstring>

namespace drv {

bool ShmDriver::open()
{
    if (page) return true;

    wchar_t sectionName[shm::nameCapacity];
    wchar_t requestName[shm::nameCapacity];
    wchar_t responseName[shm::nameCapacity];

    shm::buildName(sectionName, shm::Object::section);
    shm::buildName(requestName, shm::Object::request);
    shm::buildName(responseName, shm::Object::response);

    section = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, sectionName);
    if (!section) {
        const DWORD error = GetLastError();
        if (error == ERROR_ACCESS_DENIED) {
            lastStatus = 0xC0000022;
            snprintf(detailText, sizeof(detailText),
                     "shared section exists but access was denied (win32=%lu)",
                     (unsigned long)error);
        } else {
            lastStatus = 0xC0000034;
            snprintf(detailText, sizeof(detailText),
                     "shared section open failed (win32=%lu)",
                     (unsigned long)error);
        }
        return false;
    }

    page = MapViewOfFile(section, FILE_MAP_ALL_ACCESS, 0, 0, shm::pageSize);
    const DWORD mapError = page ? 0 : GetLastError();

    req = OpenEventW(EVENT_ALL_ACCESS, FALSE, requestName);
    const DWORD requestError = req ? 0 : GetLastError();

    rsp = OpenEventW(EVENT_ALL_ACCESS, FALSE, responseName);
    const DWORD responseError = rsp ? 0 : GetLastError();

    if (!page || !req || !rsp) {
        lastStatus = 0xC0000034;
        snprintf(detailText, sizeof(detailText),
                 "section opened, objects incomplete (view=%lu req=%lu rsp=%lu)",
                 (unsigned long)mapError, (unsigned long)requestError,
                 (unsigned long)responseError);
        close();
        return false;
    }

    return true;
}

void ShmDriver::close()
{
    if (rsp) { CloseHandle(rsp); rsp = nullptr; }
    if (req) { CloseHandle(req); req = nullptr; }
    if (page) { UnmapViewOfFile(page); page = nullptr; }
    if (section) { CloseHandle(section); section = nullptr; }
    seq = 0;
}

void ShmDriver::shutdown()
{
    std::lock_guard<std::mutex> lock(mtx);
    live = false;
    close();
}

bool ShmDriver::exchange(uint32_t pid, shm::Cmd cmd, uint64_t address, uint64_t size,
                         uint32_t count, DWORD timeoutMs, int dx, int dy)
{
    if (!page || !req || !rsp) {
        lastStatus = 0xC0000001;
        return false;
    }

    shm::Msg* msg = header();
    const uint32_t current = ++seq;

    while (WaitForSingleObject(rsp, 0) == WAIT_OBJECT_0) {}

    msg->magic = shm::magic;
    msg->cmd = (unsigned int)cmd;
    msg->seq = current;
    msg->pid = pid ? pid : target;
    msg->address = address;
    msg->size = size;
    msg->result = 0;
    msg->baseOut = 0;
    msg->cr3Out = 0;
    msg->count = count;
    msg->totalBytes = 0;
    msg->dx = dx;
    msg->dy = dy;
    msg->buildId = shm::buildId;
    msg->flags = 0;
    msg->pad[0] = 0;
    msg->pad[1] = 0;
    MemoryBarrier();

    const ULONGLONG start = GetTickCount64();
    if (!SetEvent(req)) {
        lastStatus = 0xC0000001;
        snprintf(detailText, sizeof(detailText), "SetEvent(request) failed (%lu)",
                 (unsigned long)GetLastError());
        return false;
    }

    const DWORD wait = WaitForSingleObject(rsp, timeoutMs);
    ioCount++;
    ioMs += (double)(GetTickCount64() - start);

    if (wait != WAIT_OBJECT_0) {
        lastStatus = 0xC00000B5;
        snprintf(detailText, sizeof(detailText), "no response from shared-memory driver (timeout)");
        return false;
    }

    if (msg->magic != shm::magic || msg->seq != current) {
        lastStatus = 0xC0000225;
        snprintf(detailText, sizeof(detailText),
                 "response mismatch (magic=0x%08X seq=%u/%u)",
                 msg->magic, msg->seq, current);
        return false;
    }

    const int32_t status = (int32_t)msg->result;
    lastStatus = (uint32_t)status;
    if (status < 0) {
        snprintf(detailText, sizeof(detailText), "driver returned 0x%08X", (uint32_t)status);
        return false;
    }
    return true;
}

bool ShmDriver::verifyLocked(uint32_t capsOut[27])
{
    if (!page) return false;

    uint32_t got[27] = {};
    ZeroMemory(payload(), sizeof(got));

    if (!exchange(0, shm::Cmd::verify, 0, 0, 0, 2000, 0, 0))
        return false;

    memcpy(got, payload(), sizeof(got));
    if (capsOut) memcpy(capsOut, got, sizeof(got));

    caps = got[3];
    if (got[3] != shm::buildId) {
        lastStatus = 0xC00000BB;
        snprintf(detailText, sizeof(detailText),
                 "stale driver image: reports build 0x%08X, client needs 0x%08X",
                 got[3], shm::buildId);
        return false;
    }

    engine = got[4];
    diag = got[5];
    lastStatus = 0;
    snprintf(detailText, sizeof(detailText), "shared-memory driver build 0x%08X", got[3]);
    return true;
}

bool ShmDriver::connect()
{
    std::lock_guard<std::mutex> lock(mtx);
    if (live) return true;
    if (!open()) return false;

    shm::Msg* msg = header();
    for (int i = 0; i < 150 && msg->magic != shm::magic; ++i)
        Sleep(10);

    if (msg->magic != shm::magic) {
        lastStatus = 0xC0000022;
        snprintf(detailText, sizeof(detailText),
                 "shared page is not tagged by the driver (magic=0x%08X)", msg->magic);
        close();
        return false;
    }

    if (msg->buildId != shm::buildId) {
        lastStatus = 0xC00000BB;
        caps = msg->buildId;
        snprintf(detailText, sizeof(detailText),
                 "stale driver image: reports build 0x%08X, client needs 0x%08X",
                 msg->buildId, shm::buildId);
        close();
        return false;
    }

    uint32_t got[27] = {};
    if (!verifyLocked(got)) {
        close();
        return false;
    }

    live = true;
    return true;
}

bool ShmDriver::attach(uint32_t targetPid)
{
    std::lock_guard<std::mutex> lock(mtx);
    target = targetPid;
    return live;
}

bool ShmDriver::verify(uint32_t capsOut[27])
{
    {
        std::lock_guard<std::mutex> lock(mtx);
        if (live) return verifyLocked(capsOut);
    }

    if (!connect()) return false;

    std::lock_guard<std::mutex> lock(mtx);
    return verifyLocked(capsOut);
}

uint64_t ShmDriver::getBase(uint32_t targetPid)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return 0;
    if (!exchange(targetPid, shm::Cmd::getBase, 0, 0, 0, 1000, 0, 0))
        return 0;
    return header()->baseOut;
}

uint64_t ShmDriver::getCr3(uint32_t targetPid)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return 0;
    if (!exchange(targetPid, shm::Cmd::getCr3, 0, 0, 0, 1000, 0, 0))
        return 0;
    return header()->cr3Out;
}

uint64_t ShmDriver::getPeb(uint32_t targetPid)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return 0;
    if (!exchange(targetPid, shm::Cmd::getPeb, 0, 0, 0, 1000, 0, 0))
        return 0;
    return header()->baseOut;
}

bool ShmDriver::read(uint32_t targetPid, uint64_t address, void* out, size_t size)
{
    if (!out || !size || !address) return false;

    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return false;

    uint8_t* dst = reinterpret_cast<uint8_t*>(out);
    size_t done = 0;

    while (done < size) {
        const size_t chunk = (size - done) > shm::maxIo ? (size_t)shm::maxIo : (size - done);

        if (!exchange(targetPid, shm::Cmd::read, address + done, chunk, 0, 2000, 0, 0))
            return false;

        if (header()->totalBytes != chunk) {
            lastStatus = 0xC0000001;
            snprintf(detailText, sizeof(detailText),
                     "short read (%u/%u bytes at 0x%llX)",
                     header()->totalBytes, (unsigned)chunk,
                     (unsigned long long)(address + done));
            return false;
        }

        memcpy(dst + done, payload(), chunk);
        done += chunk;
    }
    return true;
}

bool ShmDriver::write(uint32_t targetPid, uint64_t address, const void* in, size_t size)
{
    if (!in || !size || !address) return false;

    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return false;

    const uint8_t* src = reinterpret_cast<const uint8_t*>(in);
    size_t done = 0;

    while (done < size) {
        const size_t chunk = (size - done) > shm::maxIo ? (size_t)shm::maxIo : (size - done);

        memcpy(payload(), src + done, chunk);
        if (!exchange(targetPid, shm::Cmd::write, address + done, chunk, 0, 2000, 0, 0))
            return false;

        done += chunk;
    }
    return true;
}

bool ShmDriver::queryWritable(uint32_t targetPid, uint64_t address, size_t size)
{
    if (!address || !size) return false;

    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return false;

    return exchange(targetPid, shm::Cmd::queryWritable, address, size, 0, 1000, 0, 0);
}

bool ShmDriver::batchRead(uint32_t targetPid, const std::vector<shm::BatchEntry>& entries,
                          std::vector<BatchResult>& results)
{
    results.clear();
    if (entries.empty()) return true;
    results.resize(entries.size());

    std::lock_guard<std::mutex> lock(mtx);
    if (!live) return false;

    size_t i = 0;
    while (i < entries.size()) {
        size_t count = entries.size() - i;
        if (count > shm::maxBatch) count = shm::maxBatch;

        size_t inBytes = 0;
        for (size_t j = 0; j < count; ++j) {
            const auto& entry = entries[i + j];
            if (!entry.address || entry.size == 0 || entry.size > 4096) return false;
            inBytes += entry.size;
        }

        if (count * sizeof(shm::BatchEntry) > shm::payloadSize ||
            inBytes > shm::payloadSize)
            return false;

        memcpy(payload(), &entries[i], count * sizeof(shm::BatchEntry));

        if (!exchange(targetPid, shm::Cmd::batch, 0, 0, (uint32_t)count, 2000, 0, 0))
            return false;

        const size_t total = header()->totalBytes;
        const uint8_t* data = payload();
        size_t offset = 0;

        for (size_t j = 0; j < count; ++j) {
            const size_t entrySize = entries[i + j].size;
            BatchResult& result = results[i + j];

            result.address = entries[i + j].address;
            result.ok = (offset + entrySize) <= total;
            if (result.ok) {
                result.data.resize(entrySize);
                memcpy(result.data.data(), data + offset, entrySize);
            }
            offset += entrySize;
        }

        i += count;
    }
    return true;
}

bool ShmDriver::diagScan(uint32_t targetPid, uint64_t maxPhys, uint64_t out[21])
{
    (void)targetPid;
    (void)maxPhys;
    (void)out;
    return false;
}

bool ShmDriver::pteProbe(uint64_t out[16])
{
    (void)out;
    return false;
}

bool ShmDriver::mouseMove(int dx, int dy)
{
    (void)dx;
    (void)dy;
    return false;
}

}
