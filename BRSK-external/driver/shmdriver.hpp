// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <windows.h>
#include <cstdint>
#include <vector>
#include <mutex>

#include "shmproto.h"

namespace drv {

struct BatchResult {
    uint64_t address = 0;
    std::vector<uint8_t> data;
    bool ok = false;
};

class ShmDriver {
public:
    ShmDriver() = default;
    ~ShmDriver() { shutdown(); }

    bool connect();
    void shutdown();
    bool isConnected() const { return live; }

    bool attach(uint32_t targetPid);
    uint32_t targetPid() const { return target; }

    uint64_t getBase(uint32_t targetPid = 0);
    uint64_t getCr3(uint32_t targetPid = 0);
    uint64_t getPeb(uint32_t targetPid = 0);

    bool verify(uint32_t caps[27]);

    bool diagScan(uint32_t targetPid, uint64_t maxPhys, uint64_t out[21]);
    bool pteProbe(uint64_t out[16]);

    bool read(uint32_t targetPid, uint64_t address, void* out, size_t size);
    bool write(uint32_t targetPid, uint64_t address, const void* in, size_t size);
    bool queryWritable(uint32_t targetPid, uint64_t address, size_t size);

    template<typename T>
    T read(uint32_t pid, uint64_t addr, T def = {}) {
        T value{};
        if (!read(pid, addr, &value, sizeof(T))) return def;
        return value;
    }

    template<typename T>
    bool write(uint32_t pid, uint64_t addr, const T& value) {
        return write(pid, addr, &value, sizeof(T));
    }

    bool batchRead(uint32_t targetPid, const std::vector<shm::BatchEntry>& entries,
                   std::vector<BatchResult>& results);

    bool mouseMove(int dx, int dy);

    uint32_t lastError() const { return lastStatus; }
    uint32_t remoteCaps() const { return caps; }
    uint32_t engineRevision() const { return engine; }
    uint32_t engineDiag() const { return diag; }

    bool pteReady() const { return false; }
    uint32_t pteSlots() const { return 0; }
    uint32_t pteRejects() const { return 0; }
    const char* detail() const { return detailText; }

    void takeIoTime(double& ms, size_t& calls) {
        ms = ioMs;
        calls = ioCount;
        ioMs = 0;
        ioCount = 0;
    }

private:
    bool open();
    void close();
    bool verifyLocked(uint32_t caps[27]);

    bool exchange(uint32_t pid, shm::Cmd cmd, uint64_t address, uint64_t size,
                  uint32_t count, DWORD timeoutMs, int dx, int dy);

    uint8_t* payload() { return reinterpret_cast<uint8_t*>(page) + shm::payloadOffset; }
    shm::Msg* header() { return reinterpret_cast<shm::Msg*>(page); }

    std::mutex mtx;
    void* page = nullptr;
    HANDLE section = nullptr;
    HANDLE req = nullptr;
    HANDLE rsp = nullptr;
    uint32_t seq = 0;
    uint32_t target = 0;
    bool live = false;
    uint32_t lastStatus = 0;
    uint32_t caps = 0;
    uint32_t engine = 0;
    uint32_t diag = 0;
    char detailText[320] = {};
    double ioMs = 0;
    size_t ioCount = 0;
};

}
