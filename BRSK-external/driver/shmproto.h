// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

namespace shm {

constexpr unsigned int magic = 0x53484D31u;
constexpr unsigned int buildId = 0x00000004u;
constexpr unsigned int nameSeed = 0x6F1BBCD3u;
constexpr unsigned int nameCapacity = 64u;

constexpr unsigned int pageSize = 0x10000u;
constexpr unsigned int payloadOffset = 0x1000u;
constexpr unsigned int payloadSize = 0x8000u;
constexpr unsigned int maxIo = payloadSize;
constexpr unsigned int maxBatch = 64u;

enum class Object : unsigned int {
    section = 1,
    request = 2,
    response = 3
};

inline unsigned int nameMix(unsigned int value)
{
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    return value;
}

inline wchar_t nameDigit(unsigned int value)
{
    value &= 15u;
    return (wchar_t)(value < 10u ? (L'0' + value) : (L'A' + value - 10u));
}

#ifdef SHMKERNEL
inline void buildName(wchar_t* out, Object object)
{
    static const unsigned char prefix[] = {
        0xFB, 0xE5, 0xC6, 0xD4, 0xC2, 0xE9, 0xC6, 0xCA, 0xC2,
        0xC3, 0xE8, 0xC5, 0xCD, 0xC2, 0xC4, 0xD3, 0xD4, 0xFB
    };

    unsigned int at = 0;
    for (unsigned int i = 0; i < sizeof(prefix); ++i)
        out[at++] = (wchar_t)(prefix[i] ^ 0xA7u);

    unsigned int state = nameSeed ^ ((unsigned int)object * 0x9E3779B9u);
    for (unsigned int group = 0; group < 4; ++group) {
        state = nameMix(state);
        for (int bit = 28; bit >= 0; bit -= 4)
            out[at++] = nameDigit(state >> bit);
    }
    out[at] = 0;
}
#else
inline void buildName(wchar_t* out, Object object)
{
#ifdef SHMLOCAL
    const wchar_t* prefix = L"Local\\";
#else
    const wchar_t* prefix = L"Global\\";
#endif
    unsigned int at = 0;
    while (*prefix)
        out[at++] = *prefix++;

    unsigned int state = nameSeed ^ ((unsigned int)object * 0x9E3779B9u);
    for (unsigned int group = 0; group < 4; ++group) {
        state = nameMix(state);
        for (int bit = 28; bit >= 0; bit -= 4)
            out[at++] = nameDigit(state >> bit);
    }
    out[at] = 0;
}
#endif

enum class Cmd : unsigned int {
    none = 0,
    verify = 1,
    read = 2,
    write = 3,
    batch = 4,
    getBase = 5,
    getCr3 = 6,
    mouse = 7,
    queryCaps = 8,
    getPeb = 9,
    queryWritable = 10,
    diagScan = 11,
    pteProbe = 12
};

#pragma pack(push, 1)

struct Msg {
    unsigned int magic;
    unsigned int cmd;
    unsigned int seq;
    unsigned int pid;
    unsigned long long address;
    unsigned long long size;
    unsigned long long result;
    unsigned long long baseOut;
    unsigned long long cr3Out;
    unsigned int count;
    unsigned int totalBytes;
    int dx;
    int dy;
    unsigned int buildId;
    unsigned int flags;
    unsigned long long pad[2];
};

struct BatchEntry {
    unsigned long long address;
    unsigned int size;
    unsigned int pad;
};

#pragma pack(pop)

static_assert(sizeof(Msg) == 96, "bad message size");
static_assert(sizeof(BatchEntry) == 16, "bad batch entry size");

}

using BatchReadEntry = shm::BatchEntry;
