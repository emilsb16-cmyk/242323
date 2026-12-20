// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#include <ntifs.h>
#include <ntddk.h>
#include <ntimage.h>

#include "imagehide.hpp"
#include "state.hpp"
#include "driverapi.hpp"

void hideImage()
{
    if (imageBase < 0xFFFF000000000000ull || imageSize < 0x1000 || imageSize > 0x2000000)
        return;
    if (!mmIsAddressValid((PVOID)(ULONG_PTR)imageBase)) return;

    PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)(ULONG_PTR)imageBase;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    if (dos->e_lfanew <= 0 || dos->e_lfanew > 0x800) return;

    PIMAGE_NT_HEADERS64 nt = (PIMAGE_NT_HEADERS64)((unsigned char*)dos + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return;
    if (nt->FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER64)) return;

    nt->FileHeader.TimeDateStamp = 0;
    nt->FileHeader.PointerToSymbolTable = 0;
    nt->FileHeader.NumberOfSymbols = 0;
    nt->OptionalHeader.CheckSum = 0;

    if (nt->OptionalHeader.NumberOfRvaAndSizes > IMAGE_DIRECTORY_ENTRY_DEBUG) {
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG].VirtualAddress = 0;
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG].Size = 0;
    }
    if (nt->OptionalHeader.NumberOfRvaAndSizes > IMAGE_DIRECTORY_ENTRY_SECURITY) {
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_SECURITY].VirtualAddress = 0;
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_SECURITY].Size = 0;
    }

    PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(nt);
    for (USHORT i = 0; i < nt->FileHeader.NumberOfSections && i < 32; ++i)
        memset(section[i].Name, 0, 8);

    dos->e_magic = 0;
    dos->e_lfanew = 0;
}
