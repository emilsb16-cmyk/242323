# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Read the IL2CPP global-metadata.dat header and section table.

Unity 2022 versions 29 and 31 use a fixed table of (offset, size) pairs.
Unity 6000.3 (metadata 39) uses (offset, size, count) triples, so the entry
counts in that table are also reported.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from pathlib import Path

MAGIC = 0xFAB11BAF
COUNTED_VERSION = 39
FIXED_VERSIONS = (29, 31)

# Section order shared by metadata versions 29, 31 and 39.
SECTION_NAMES = (
    "stringLiterals",
    "stringLiteralData",
    "strings",
    "events",
    "properties",
    "methods",
    "parameterDefaultValues",
    "fieldDefaultValues",
    "fieldAndParameterDefaultValueData",
    "fieldMarshaledSizes",
    "parameters",
    "fields",
    "genericParameters",
    "genericParameterConstraints",
    "genericContainers",
    "nestedTypes",
    "interfaces",
    "vtableMethods",
    "interfaceOffsets",
    "typeDefinitions",
    "images",
    "assemblies",
    "fieldRefs",
    "referencedAssemblies",
    "attributeData",
    "attributeDataRanges",
    "unresolvedIndirectCallParameterTypes",
    "unresolvedIndirectCallParameterRanges",
    "windowsRuntimeTypeNames",
    "windowsRuntimeStrings",
    "exportedTypeDefinitions",
)


@dataclass(slots=True)
class MetaSection:
    name: str
    offset: int
    size: int
    count: int | None = None


@dataclass(slots=True)
class MetaHeader:
    path: str
    file_size: int
    magic: int | None = None
    version: int | None = None
    header_bytes: int = 0
    counted: bool = False
    sections: list[MetaSection] = field(default_factory=list)
    error: str = ""
    notes: list[str] = field(default_factory=list)

    def section(self, name: str) -> MetaSection | None:
        for item in self.sections:
            if item.name == name:
                return item
        return None

    def counts(self) -> dict[str, int]:
        return {
            item.name: item.count
            for item in self.sections
            if item.count is not None
        }


def read_metadata(path: str | Path) -> MetaHeader:
    file_path = Path(path)
    file_size = file_path.stat().st_size
    header = MetaHeader(path=str(file_path), file_size=file_size)

    with file_path.open("rb") as handle:
        prefix = handle.read(8)
        if len(prefix) < 8:
            header.error = "file is shorter than the 8-byte magic/version prefix"
            return header
        header.magic, header.version = struct.unpack("<Ii", prefix)
        if header.magic != MAGIC:
            header.error = (
                f"bad magic 0x{header.magic:08X} "
                f"(expected 0x{MAGIC:08X}); file may be encrypted"
            )
            return header
        if header.version not in FIXED_VERSIONS and header.version != COUNTED_VERSION:
            header.error = (
                f"metadata version {header.version} is not mapped "
                f"(supported: {', '.join(str(v) for v in FIXED_VERSIONS + (COUNTED_VERSION,))})"
            )
            return header

        header.counted = header.version == COUNTED_VERSION
        entry_size = 12 if header.counted else 8
        header.header_bytes = 8 + entry_size * len(SECTION_NAMES)
        table = handle.read(entry_size * len(SECTION_NAMES))
        if len(table) != entry_size * len(SECTION_NAMES):
            header.error = "metadata file ends inside the section table"
            return header

        for index, name in enumerate(SECTION_NAMES):
            base = index * entry_size
            offset, size = struct.unpack_from("<II", table, base)
            count = (
                struct.unpack_from("<I", table, base + 8)[0]
                if header.counted
                else None
            )
            header.sections.append(MetaSection(name=name, offset=offset, size=size, count=count))

    if header.sections and header.sections[0].offset != header.header_bytes:
        header.notes.append(
            f"first section starts at 0x{header.sections[0].offset:X}, "
            f"expected 0x{header.header_bytes:X}"
        )

    for item in header.sections:
        if item.offset + item.size > file_size:
            header.error = (
                f"section {item.name} ends at 0x{item.offset + item.size:X}, "
                f"past the 0x{file_size:X}-byte file"
            )
            break

    occupied = sorted(
        (item for item in header.sections if item.size > 0), key=lambda item: item.offset
    )
    for previous, current in zip(occupied, occupied[1:]):
        if previous.offset + previous.size > current.offset:
            header.notes.append(
                f"sections {previous.name} and {current.name} overlap"
            )
            break

    return header
