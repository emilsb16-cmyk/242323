# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Minimal PE parser: headers, sections, export table, file version, hash."""

from __future__ import annotations

import ctypes
import hashlib
import struct
from ctypes import wintypes
from dataclasses import dataclass, field
from pathlib import Path

MACHINE_NAMES = {
    0x014C: "x86",
    0x8664: "x64",
    0x01C0: "arm",
    0x01C4: "armv7",
    0xAA64: "arm64",
    0x0200: "ia64",
}


class PEFormatError(ValueError):
    """Raised when a file is not a readable PE image."""


@dataclass(slots=True)
class Section:
    name: str
    va: int
    vsize: int
    raw_offset: int
    raw_size: int
    flags: int


@dataclass(slots=True)
class Export:
    name: str
    ordinal: int
    rva: int
    forwarder: str = ""


@dataclass(slots=True)
class PEInfo:
    path: str
    file_size: int
    machine: int = 0
    timestamp: int = 0
    characteristics: int = 0
    image_base: int = 0
    entry_rva: int = 0
    size_of_image: int = 0
    size_of_headers: int = 0
    checksum: int = 0
    is_64: bool = False
    sections: list[Section] = field(default_factory=list)
    exports: list[Export] = field(default_factory=list)
    export_count: int = 0

    @property
    def machine_name(self) -> str:
        return MACHINE_NAMES.get(self.machine, f"0x{self.machine:04X}")


def sha256_file(path: str | Path, chunk_size: int = 1 << 20) -> str:
    digest = hashlib.sha256()
    with Path(path).open("rb") as handle:
        for chunk in iter(lambda: handle.read(chunk_size), b""):
            digest.update(chunk)
    return digest.hexdigest()


class _VSFixedFileInfo(ctypes.Structure):
    _fields_ = [
        ("dwSignature", wintypes.DWORD),
        ("dwStrucVersion", wintypes.DWORD),
        ("dwFileVersionMS", wintypes.DWORD),
        ("dwFileVersionLS", wintypes.DWORD),
        ("dwProductVersionMS", wintypes.DWORD),
        ("dwProductVersionLS", wintypes.DWORD),
        ("dwFileFlagsMask", wintypes.DWORD),
        ("dwFileFlags", wintypes.DWORD),
        ("dwFileOS", wintypes.DWORD),
        ("dwFileType", wintypes.DWORD),
        ("dwFileSubtype", wintypes.DWORD),
        ("dwFileDateMS", wintypes.DWORD),
        ("dwFileDateLS", wintypes.DWORD),
    ]


def file_version(path: str | Path) -> str:
    """Read the fixed file version from the PE version resource."""
    try:
        version = ctypes.WinDLL("version", use_last_error=True)
        version.GetFileVersionInfoSizeW.argtypes = [
            wintypes.LPCWSTR,
            ctypes.POINTER(wintypes.DWORD),
        ]
        version.GetFileVersionInfoSizeW.restype = wintypes.DWORD
        version.GetFileVersionInfoW.argtypes = [
            wintypes.LPCWSTR,
            wintypes.DWORD,
            wintypes.DWORD,
            ctypes.c_void_p,
        ]
        version.GetFileVersionInfoW.restype = wintypes.BOOL
        version.VerQueryValueW.argtypes = [
            ctypes.c_void_p,
            wintypes.LPCWSTR,
            ctypes.POINTER(ctypes.c_void_p),
            ctypes.POINTER(wintypes.UINT),
        ]
        version.VerQueryValueW.restype = wintypes.BOOL

        target = str(path)
        size = version.GetFileVersionInfoSizeW(target, None)
        if not size:
            return ""
        block = ctypes.create_string_buffer(size)
        if not version.GetFileVersionInfoW(target, 0, size, block):
            return ""
        pointer = ctypes.c_void_p()
        length = wintypes.UINT()
        if not version.VerQueryValueW(
            block, "\\", ctypes.byref(pointer), ctypes.byref(length)
        ):
            return ""
        info = ctypes.cast(pointer, ctypes.POINTER(_VSFixedFileInfo)).contents
        if info.dwSignature != 0xFEEF04BD:
            return ""
        ms, ls = info.dwFileVersionMS, info.dwFileVersionLS
        return f"{ms >> 16}.{ms & 0xFFFF}.{ls >> 16}.{ls & 0xFFFF}"
    except OSError:
        return ""


def parse_pe(path: str | Path, with_exports: bool = True) -> PEInfo:
    file_path = Path(path)
    file_size = file_path.stat().st_size
    if file_size < 0x40:
        raise PEFormatError("file is too small for a PE image")
    info = PEInfo(path=str(file_path), file_size=file_size)

    with file_path.open("rb") as handle:

        def read_at(offset: int, size: int) -> bytes:
            if offset < 0 or size < 0 or offset + size > file_size:
                raise PEFormatError(
                    f"read outside file at 0x{offset:X} (+0x{size:X})"
                )
            handle.seek(offset)
            data = handle.read(size)
            if len(data) != size:
                raise PEFormatError(f"short read at 0x{offset:X}")
            return data

        def read_cstring(offset: int) -> str:
            handle.seek(offset)
            raw = handle.read(512)
            return raw.split(b"\0", 1)[0].decode("ascii", "replace")

        if read_at(0, 2) != b"MZ":
            raise PEFormatError("missing MZ signature")
        pe_offset = struct.unpack("<I", read_at(0x3C, 4))[0]
        if pe_offset < 0x40 or pe_offset + 0x18 > file_size:
            raise PEFormatError(f"invalid PE header offset 0x{pe_offset:X}")
        if read_at(pe_offset, 4) != b"PE\0\0":
            raise PEFormatError("missing PE signature")

        (
            machine,
            section_count,
            timestamp,
            _symbol_table,
            _symbol_count,
            optional_size,
            characteristics,
        ) = struct.unpack("<HHIIIHH", read_at(pe_offset + 4, 20))
        info.machine = machine
        info.timestamp = timestamp
        info.characteristics = characteristics

        optional_offset = pe_offset + 24
        if optional_size < 0x70 or optional_offset + optional_size > file_size:
            raise PEFormatError("invalid optional header size")
        optional = read_at(optional_offset, min(optional_size, 0x1000))
        magic = struct.unpack_from("<H", optional, 0)[0]
        if magic == 0x20B:
            info.is_64 = True
            directory_count_offset = 108
            directory_offset = 112
        elif magic == 0x10B:
            info.is_64 = False
            directory_count_offset = 92
            directory_offset = 96
        else:
            raise PEFormatError(f"unknown optional header magic 0x{magic:X}")

        info.entry_rva = struct.unpack_from("<I", optional, 16)[0]
        if info.is_64:
            info.image_base = struct.unpack_from("<Q", optional, 24)[0]
        else:
            info.image_base = struct.unpack_from("<I", optional, 28)[0]
        info.size_of_image = struct.unpack_from("<I", optional, 56)[0]
        info.size_of_headers = struct.unpack_from("<I", optional, 60)[0]
        info.checksum = struct.unpack_from("<I", optional, 64)[0]

        section_offset = optional_offset + optional_size
        for index in range(min(section_count, 96)):
            raw = read_at(section_offset + index * 40, 40)
            name = raw[:8].split(b"\0", 1)[0].decode("ascii", "replace")
            vsize, va, raw_size, raw_offset = struct.unpack_from("<IIII", raw, 8)
            flags = struct.unpack_from("<I", raw, 36)[0]
            info.sections.append(
                Section(
                    name=name,
                    va=va,
                    vsize=vsize,
                    raw_offset=raw_offset,
                    raw_size=raw_size,
                    flags=flags,
                )
            )

        if not with_exports:
            return info

        try:
            directory_count = struct.unpack_from(
                "<I", optional, directory_count_offset
            )[0]
        except struct.error:
            return info
        if directory_count == 0 or len(optional) < directory_offset + 8:
            return info
        export_rva, export_size = struct.unpack_from("<II", optional, directory_offset)
        if export_rva == 0:
            return info

        def rva_to_offset(rva: int) -> int | None:
            if rva < info.size_of_headers and rva < file_size:
                return rva
            for section in info.sections:
                span = max(section.vsize, section.raw_size)
                if section.va <= rva < section.va + span:
                    delta = rva - section.va
                    if delta < section.raw_size:
                        offset = section.raw_offset + delta
                        if offset < file_size:
                            return offset
            return None

        export_offset = rva_to_offset(export_rva)
        if export_offset is None:
            raise PEFormatError(
                f"export directory RVA 0x{export_rva:X} is not backed by file data"
            )
        (
            _flags,
            _stamp,
            _major,
            _minor,
            _name_rva,
            base,
            function_count,
            name_count,
            functions_rva,
            names_rva,
            ordinals_rva,
        ) = struct.unpack("<IIHHIIIIIII", read_at(export_offset, 40))

        if function_count > 0x40000 or name_count > 0x40000:
            raise PEFormatError("implausible export table size")
        info.export_count = function_count
        functions_offset = rva_to_offset(functions_rva)
        names_offset = rva_to_offset(names_rva)
        ordinals_offset = rva_to_offset(ordinals_rva)
        if (
            name_count == 0
            or functions_offset is None
            or names_offset is None
            or ordinals_offset is None
        ):
            return info

        functions = (
            struct.unpack(f"<{function_count}I", read_at(functions_offset, function_count * 4))
            if function_count
            else ()
        )
        name_rvas = struct.unpack(f"<{name_count}I", read_at(names_offset, name_count * 4))
        ordinal_indexes = struct.unpack(
            f"<{name_count}H", read_at(ordinals_offset, name_count * 2)
        )

        for index in range(name_count):
            ordinal_index = ordinal_indexes[index]
            if ordinal_index >= len(functions):
                continue
            function_rva = functions[ordinal_index]
            if function_rva == 0:
                continue
            name_offset = rva_to_offset(name_rvas[index])
            if name_offset is None:
                continue
            name = read_cstring(name_offset)
            if not name:
                continue
            forwarder = ""
            if export_rva <= function_rva < export_rva + export_size:
                forward_offset = rva_to_offset(function_rva)
                if forward_offset is not None:
                    forwarder = read_cstring(forward_offset)
            info.exports.append(
                Export(
                    name=name,
                    ordinal=base + ordinal_index,
                    rva=function_rva,
                    forwarder=forwarder,
                )
            )

    info.exports.sort(key=lambda item: item.name.lower())
    return info
