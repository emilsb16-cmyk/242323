# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Resolve IL2CPP class field offsets from GameAssembly.dll and metadata.

The fieldOffsets table lives in the binary's Il2CppMetadataRegistration.
There is no exported symbol for it, so the registration is located by its
typeDefinitions counts and validated against the module's pointer range.

Field offsets are the IL2CPP registration values for instance fields:
relative to the managed object pointer, with the object header at +0x10.
Const/static values and literal entries are filtered out by the instance-size
fit (offset >= 0x10, offset < instance_size) and by offset uniqueness.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from pathlib import Path

from . import metadata as meta_mod
from . import pe as pe_mod

HIGHLIGHT_CLASSES = (
    "Models.Models.WorldEntities.WorldEntitiesModel",
    "Models.Models.BattleCharacter.BattleCharacterModel",
    "Models.Models.TransformModel.CharacterTransformModel",
    "Game.Battle.Entities.Player.Camera.BattleCameraModel",
    "Game.Battle.EntityModel.Player.PlayerEntityModel",
    "Game.Battle.BattleModel",
    "Game.Game",
    "Game.GameModel",
)

# Il2CppMetadataRegistration, 64-bit: count at +0x00, pointer at +0x08, stride 0x10.
_META_REG_TYPES_COUNT = 0x30
_META_REG_TYPES = 0x38
_META_REG_FIELD_COUNT = 0x50
_META_REG_FIELDS = 0x58
_META_REG_SIZES_COUNT = 0x60
_META_REG_SIZES = 0x68


@dataclass(slots=True)
class FieldOffset:
    name: str
    offset: int


@dataclass(slots=True)
class ClassFields:
    index: int
    namespace: str
    name: str
    instance_size: int
    static_size: int
    fields: list[FieldOffset] = field(default_factory=list)

    @property
    def full_name(self) -> str:
        return f"{self.namespace}.{self.name}" if self.namespace else self.name


@dataclass(slots=True)
class FieldResult:
    available: bool = False
    error: str = ""
    registration_rva: int = 0
    type_count: int = 0
    class_count: int = 0
    field_count: int = 0
    classes: list[ClassFields] = field(default_factory=list)
    highlights: list[ClassFields] = field(default_factory=list)


def _index_width(entries: int) -> int:
    if entries <= 0xFF:
        return 1
    if entries <= 0xFFFF:
        return 2
    return 4


_TYPE_SIZES = {
    2: 1,   # bool
    3: 2,   # char
    4: 1,   # i1
    5: 1,   # u1
    6: 2,   # i2
    7: 2,   # u2
    8: 4,   # i4
    9: 4,   # u4
    10: 8,  # i8
    11: 8,  # u8
    12: 4,  # r4
    13: 8,  # r8
    14: 8,  # string
    15: 8,  # ptr
    16: 8,  # byref
    18: 8,  # class
    19: 8,  # var
    20: 8,  # array
    21: 8,  # generic instance
    22: 8,  # typedbyref
    24: 8,  # intptr
    25: 8,  # uintptr
    28: 8,  # object
    29: 8,  # szarray
}


def filter_instance_fields(
    names: list[str], offsets: list[int], sizes: list[int], instance_size: int
) -> list[FieldOffset]:
    """Keep fields that fit the instance block without overlapping.

    IL2CPP lays instance fields out sequentially. A field whose offset is
    inside a field already accepted in metadata order is a const/static entry
    leaking through the registration table, so it is dropped.
    """
    occupied: set[int] = set()
    kept: dict[int, str] = {}
    previous = 0x0F
    for name, offset, size in zip(names, offsets, sizes):
        if not name:
            continue
        span = max(1, int(size))
        if offset < 0x10 or offset >= instance_size:
            continue
        if offset <= previous:
            continue
        if offset + span > instance_size:
            continue
        positions = range(offset, offset + span)
        if any(position in occupied for position in positions):
            continue
        occupied.update(positions)
        previous = offset
        kept[offset] = name
    return [FieldOffset(name=kept[offset], offset=offset) for offset in sorted(kept)]


def extract(
    gameassembly: str | Path,
    metadata_path: str | Path,
    highlights: tuple[str, ...] = HIGHLIGHT_CLASSES,
) -> FieldResult:
    try:
        return _extract(Path(gameassembly), Path(metadata_path), highlights)
    except (OSError, ValueError, struct.error) as exc:
        return FieldResult(error=f"{type(exc).__name__}: {exc}")


def _extract(
    gameassembly: Path, metadata_path: Path, highlights: tuple[str, ...]
) -> FieldResult:
    header = meta_mod.read_metadata(metadata_path)
    if header.error:
        raise ValueError(header.error)
    if header.version != meta_mod.COUNTED_VERSION:
        raise ValueError(
            f"field offsets need metadata version {meta_mod.COUNTED_VERSION} "
            f"(found {header.version})"
        )

    type_defs = header.section("typeDefinitions")
    fields_section = header.section("fields")
    strings = header.section("strings")
    containers = header.section("genericContainers")
    if not type_defs or not fields_section or not strings:
        raise ValueError("metadata is missing a type/field/string section")
    if type_defs.count == 0 or fields_section.count == 0:
        raise ValueError("metadata has no type or field records")

    type_def_record = type_defs.size // type_defs.count
    if type_def_record * type_defs.count != type_defs.size:
        raise ValueError("typeDefinitions section has a partial record")
    generic_width = _index_width(containers.count if containers else 0)
    field_type_width = (type_def_record - 68 - generic_width) // 3
    if field_type_width not in (1, 2, 4) or (
        type_def_record != 68 + 3 * field_type_width + generic_width
    ):
        raise ValueError("metadata typeDefinition record layout is not recognized")
    field_record = fields_section.size // fields_section.count
    if field_record * fields_section.count != fields_section.size:
        raise ValueError("fields section has a partial record")
    if field_record != 8 + field_type_width:
        raise ValueError("metadata field record layout is not recognized")

    ga = pe_mod.parse_pe(gameassembly, with_exports=False)
    raw = gameassembly.read_bytes()
    if len(raw) != gameassembly.stat().st_size:
        raise ValueError("could not read the full GameAssembly.dll image")
    meta_raw = metadata_path.read_bytes()
    if strings.offset + strings.size > len(meta_raw):
        raise ValueError("metadata string section is outside the file")
    string_pool = meta_raw[strings.offset : strings.offset + strings.size]

    def in_image(address: int) -> bool:
        return ga.image_base <= address < ga.image_base + ga.size_of_image

    def rva_to_offset(rva: int) -> int | None:
        for section in ga.sections:
            if section.va <= rva < section.va + max(section.vsize, section.raw_size):
                delta = rva - section.va
                if delta < section.raw_size:
                    offset = section.raw_offset + delta
                    if offset < len(raw):
                        return offset
        return None

    def read_va(address: int, size: int) -> bytes | None:
        offset = rva_to_offset(address - ga.image_base)
        if offset is None or offset + size > len(raw):
            return None
        return raw[offset : offset + size]

    def read_u32(buffer: bytes, offset: int) -> int:
        return struct.unpack_from("<I", buffer, offset)[0]

    def read_u64(buffer: bytes, offset: int) -> int:
        return struct.unpack_from("<Q", buffer, offset)[0]

    def string_at(index: int) -> str:
        if index < 0 or index >= len(string_pool):
            return ""
        end = string_pool.find(b"\0", index)
        if end < 0:
            return ""
        return string_pool[index:end].decode("utf-8", "replace")

    registration = _find_registration(
        ga, raw, type_defs.count, read_va, in_image
    )
    (
        registration_rva,
        field_table_ptr,
        sizes_table_ptr,
        types_table_ptr,
        type_count,
    ) = registration

    field_block = read_va(field_table_ptr, 8 * type_defs.count)
    size_block = read_va(sizes_table_ptr, 8 * type_defs.count)
    types_block = read_va(types_table_ptr, 8 * type_count)
    if field_block is None or size_block is None or types_block is None:
        raise ValueError("IL2CPP registration tables are outside the image")
    field_table = struct.unpack(f"<{type_defs.count}Q", field_block)
    sizes_table = struct.unpack(f"<{type_defs.count}Q", size_block)
    types_table = struct.unpack(f"<{type_count}Q", types_block)

    def sizes_at(index: int) -> tuple[int, int]:
        pointer = sizes_table[index]
        if pointer == 0:
            return 0, 0
        block = read_va(pointer, 16)
        if block is None:
            return 0, 0
        instance_size, _native_size, static_size, _thread_static = struct.unpack(
            "<IiiI", block
        )
        return instance_size, static_size

    def type_record(index: int) -> tuple[str, str, int, int]:
        at = type_defs.offset + index * type_def_record
        name = string_at(read_u32(meta_raw, at))
        namespace = string_at(read_u32(meta_raw, at + 4))
        starts = at + 12 + 3 * field_type_width + generic_width
        field_start = read_u32(meta_raw, starts)
        field_count = struct.unpack_from("<H", meta_raw, starts + 32)[0]
        return name, namespace, field_start, field_count

    def field_name(index: int) -> str:
        at = fields_section.offset + index * field_record
        return string_at(read_u32(meta_raw, at))

    def field_type_index(index: int) -> int:
        at = fields_section.offset + index * field_record
        return read_u32(meta_raw, at + 4)

    type_size_cache: dict[int, int] = {}

    def field_size(type_index: int) -> int:
        cached = type_size_cache.get(type_index)
        if cached is not None:
            return cached
        size = 8
        if 0 <= type_index < len(types_table):
            type_pointer = types_table[type_index]
            block = read_va(type_pointer, 16) if type_pointer else None
            if block is not None:
                bits = read_u32(block, 8)
                code = (bits >> 16) & 0xFF
                # Value-type sizes are not reliable without the class metadata;
                # use a pointer-sized span and rely on monotonic ordering for
                # const/static entries that follow the instance block.
                size = _TYPE_SIZES.get(code, 8)
        type_size_cache[type_index] = size
        return size

    classes: list[ClassFields] = []
    seen: set[tuple] = set()
    for index in range(type_defs.count):
        pointer = field_table[index]
        if pointer == 0:
            continue
        name, namespace, field_start, field_count = type_record(index)
        if not name or field_count == 0:
            continue
        if field_start + field_count > fields_section.count:
            continue
        block = read_va(pointer, 4 * field_count)
        if block is None:
            continue
        offsets = struct.unpack(f"<{field_count}i", block)
        instance_size, static_size = sizes_at(index)
        if instance_size <= 0x10:
            continue
        names = [field_name(field_start + position) for position in range(field_count)]
        sizes = [
            field_size(field_type_index(field_start + position))
            for position in range(field_count)
        ]
        kept = filter_instance_fields(names, list(offsets), sizes, instance_size)
        if not kept:
            continue
        key = (
            namespace,
            name,
            tuple((item.name, item.offset) for item in kept),
        )
        if key in seen:
            continue
        seen.add(key)
        classes.append(
            ClassFields(
                index=index,
                namespace=namespace,
                name=name,
                instance_size=instance_size,
                static_size=static_size,
                fields=kept,
            )
        )

    classes.sort(key=lambda item: (item.namespace, item.name, item.index))
    by_name: dict[str, ClassFields] = {}
    for item in classes:
        by_name.setdefault(item.full_name, item)
    highlighted = [by_name[name] for name in highlights if name in by_name]

    return FieldResult(
        available=True,
        registration_rva=registration_rva,
        type_count=type_count,
        class_count=len(classes),
        field_count=sum(len(item.fields) for item in classes),
        classes=classes,
        highlights=highlighted,
    )


def _find_registration(ga, raw, type_def_count, read_va, in_image):
    needle = struct.pack("<I", type_def_count)
    candidates: dict[int, tuple[int, int, int, int]] = {}

    for section in ga.sections:
        if section.raw_size < 0x100:
            continue
        data = raw[section.raw_offset : section.raw_offset + section.raw_size]
        position = data.find(needle)
        scanned = 0
        while position >= 0 and scanned < 10000:
            scanned += 1
            reg = position - _META_REG_FIELD_COUNT
            if (
                reg >= 0
                and reg + 0x70 <= len(data)
                and (section.va + reg) % 8 == 0
                and struct.unpack_from("<I", data, reg + _META_REG_SIZES_COUNT)[0]
                == type_def_count
            ):
                field_ptr = struct.unpack_from(
                    "<Q", data, reg + _META_REG_FIELDS
                )[0]
                sizes_ptr = struct.unpack_from("<Q", data, reg + _META_REG_SIZES)[0]
                types_ptr = struct.unpack_from("<Q", data, reg + _META_REG_TYPES)[0]
                types_count = struct.unpack_from(
                    "<Q", data, reg + _META_REG_TYPES_COUNT
                )[0]
                pointers = (field_ptr, sizes_ptr, types_ptr)
                if (
                    1 <= types_count <= 10_000_000
                    and all(in_image(pointer) for pointer in pointers)
                    and _table_ok(field_ptr, type_def_count, read_va, in_image)
                    and _table_ok(sizes_ptr, type_def_count, read_va, in_image)
                    and _table_ok(types_ptr, min(types_count, 8), read_va, in_image)
                ):
                    candidates[section.va + reg] = (
                        section.va + reg,
                        field_ptr,
                        sizes_ptr,
                        types_ptr,
                        int(types_count),
                    )
            position = data.find(needle, position + 1)

    if not candidates:
        raise ValueError(
            "IL2CPP metadata registration not found; this build layout is not mapped"
        )
    if len(candidates) > 1:
        raise ValueError(
            f"IL2CPP metadata registration is ambiguous ({len(candidates)} candidates)"
        )
    return next(iter(candidates.values()))


def _table_ok(pointer: int, count: int, read_va, in_image) -> bool:
    if count <= 0:
        return False
    block = read_va(pointer, min(count, 8) * 8)
    if block is None:
        return False
    nonzero = False
    for index in range(min(count, 8)):
        entry = struct.unpack_from("<Q", block, index * 8)[0]
        if entry == 0:
            continue
        if not in_image(entry):
            return False
        nonzero = True
    return nonzero
