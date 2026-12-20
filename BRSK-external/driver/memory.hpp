// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include "shmdriver.hpp"
#include <cstdint>
#include <type_traits>
#include <string>
#include <cstdio>
#include <windows.h>
#include <tlhelp32.h>
#include <winternl.h>

#pragma comment(lib, "ntdll.lib")

class Memory {
public:
    bool init(drv::ShmDriver* driverPtr, uint32_t processId) {
        drvPtr = driverPtr;
        this->processId = processId;

        if (drvPtr && processId) drvPtr->attach(processId);

        baseAddress = (drvPtr && processId) ? drvPtr->getBase(processId) : 0;
        return drvPtr && drvPtr->isConnected() && baseAddress != 0;
    }

    uint64_t base() const { return baseAddress; }
    uint32_t pid() const { return processId; }
    drv::ShmDriver* driver() const { return drvPtr; }

    uint64_t getModuleBase(const wchar_t* moduleName) const {
        if (!processId || !drvPtr) return 0;

        uint64_t peb = drvPtr->getPeb(processId);
        if (!peb) return 0;

        uint64_t ldr = read<uint64_t>(peb + 0x18, 0);
        if (!ldr) return 0;
        uint64_t listHead = read<uint64_t>(ldr + 0x10, 0);
        if (!listHead) return 0;

        uint64_t current = read<uint64_t>(listHead, 0);
        while (current && current != listHead) {
            uint64_t dllBase = read<uint64_t>(current + 0x30, 0);
            if (dllBase) {
                uint64_t nameBuffer = read<uint64_t>(current + 0x60, 0);
                if (nameBuffer) {
                    std::wstring name = readWstring(nameBuffer, 64);
                    if (_wcsicmp(name.c_str(), moduleName) == 0)
                        return dllBase;
                }
            }
            current = read<uint64_t>(current, 0);
        }
        return 0;
    }

    template<typename T>
    T read(uint64_t addr, T def = {}) const {
        if (!drvPtr || !addr) return def;
        T value{};
        if (!drvPtr->read(processId, addr, &value, sizeof(T))) return def;
        return value;
    }

    template<typename T>
    bool write(uint64_t addr, const T& value) const {
        if (!drvPtr || !addr) return false;
        return drvPtr->write(processId, addr, &value, sizeof(T));
    }

    bool readBuf(uint64_t addr, void* out, size_t size) const {
        if (!drvPtr || !addr || !out || !size) return false;
        return drvPtr->read(processId, addr, out, size);
    }

    bool writeBuf(uint64_t addr, const void* in, size_t size) const {
        if (!drvPtr || !addr || !in || !size) return false;
        return drvPtr->write(processId, addr, in, size);
    }

    bool writable(uint64_t addr, size_t size) const {
        if (!drvPtr || !addr || !size) return false;
        return drvPtr->queryWritable(processId, addr, size);
    }

    std::wstring readWstring(uint64_t addr, size_t maxChars = 64) const {
        std::wstring text;
        if (!addr) return text;
        for (size_t i = 0; i < maxChars; ++i) {
            wchar_t c = read<wchar_t>(addr + i * 2);
            if (c == 0) break;
            text.push_back(c);
        }
        return text;
    }

private:
    drv::ShmDriver* drvPtr = nullptr;
    uint32_t processId = 0;
    uint64_t baseAddress = 0;
};
