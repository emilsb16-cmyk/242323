# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Render the dump as a text report, JSON data and a C++ offset header."""

from __future__ import annotations

import json
import re
from pathlib import Path

RULE = "=" * 96
SUBRULE = "-" * 96


def _show(value) -> str:
    if value is None or value == "":
        return "-"
    return str(value)


def _hex(value) -> str:
    return f"0x{value:X}" if isinstance(value, int) and value else "-"


def _kv(label: str, value, label_width: int = 20) -> str:
    return f"  {label:<{label_width}} {value}"


def render_text(data: dict) -> str:
    tool = data.get("tool", {})
    host = data.get("host", {})
    game = data.get("game", {})
    process = data.get("process", {})
    files = data.get("files", {})
    metadata = data.get("metadata", {})
    offsets = data.get("offsets", {}).get("il2cpp", [])
    gameassembly = files.get("gameassembly", {})
    pe = gameassembly.get("pe", {})

    lines: list[str] = []
    lines.append("ROB RUN :: OFFSETS DUMP")
    lines.append(RULE)
    lines.append(_kv("generated", _show(tool.get("generated_local"))))
    lines.append(_kv("tool", f"{tool.get('name', 'RobRun Offsets Dumper')} {tool.get('version', '')}"))
    lines.append(
        _kv(
            "host",
            f"{_show(host.get('os'))} | {_show(host.get('arch'))} | "
            f"admin: {_show(host.get('admin'))}",
        )
    )
    lines.append("")

    lines.append("[ BUILD ]")
    lines.append(_kv("name", _show(game.get("name"))))
    lines.append(_kv("install", _show(game.get("install_dir"))))
    lines.append(_kv("executable", _show(game.get("exe_name"))))
    lines.append(_kv("steam app id", _show(game.get("steam_app_id"))))
    lines.append(_kv("steam build id", _show(game.get("steam_build_id"))))
    lines.append(_kv("unityplayer ver", _show(game.get("unity_version"))))
    lines.append(_kv("build tag", _show(game.get("build_tag"))))
    lines.append(_kv("gameassembly", _show(gameassembly.get("path"))))
    lines.append(_kv("file size", f"{gameassembly.get('size', 0):,} bytes"))
    lines.append(_kv("sha256", _show(gameassembly.get("sha256"))))
    lines.append(_kv("file version", _show(gameassembly.get("version"))))
    if gameassembly.get("error"):
        lines.append(_kv("error", gameassembly["error"]))
    if pe:
        lines.append(_kv("machine", _show(pe.get("machine"))))
        lines.append(
            _kv(
                "pe timestamp",
                f"{_hex(pe.get('timestamp'))} ({_show(pe.get('timestamp_utc'))})",
            )
        )
        lines.append(_kv("image base", _hex(pe.get("image_base"))))
        lines.append(_kv("size of image", _hex(pe.get("size_of_image"))))
        lines.append(_kv("entry rva", _hex(pe.get("entry_rva"))))
        lines.append(_kv("named exports", f"{len(gameassembly.get('exports', [])):,}"))
    lines.append("")

    lines.append("[ PROCESS ]")
    lines.append(
        _kv(
            "state",
            f"{_show(process.get('state'))}"
            + (f" (pid {process['pid']})" if process.get("pid") else ""),
        )
    )
    lines.append(_kv("image", _show(process.get("image"))))
    lines.append(_kv("architecture", _show(process.get("arch"))))
    lines.append(_kv("module base", _hex(process.get("module_base"))))
    lines.append(_kv("module size", _hex(process.get("module_size"))))
    for note in process.get("notes", []):
        lines.append(_kv("note", note))
    lines.append("")

    lines.append("[ METADATA ]")
    lines.append(_kv("path", _show(metadata.get("path"))))
    lines.append(_kv("version", _show(metadata.get("version"))))
    lines.append(_kv("table", "offset + size + count" if metadata.get("counted") else "offset + size"))
    lines.append(_kv("header size", f"{metadata.get('header_bytes', 0)} bytes"))
    lines.append(_kv("sections", f"{len(metadata.get('sections', []))}"))
    counts = metadata.get("counts", {})
    for key in ("typeDefinitions", "methods", "fields", "images", "assemblies"):
        if key in counts:
            lines.append(_kv(key, f"{counts[key]:,}"))
    if metadata.get("error"):
        lines.append(_kv("error", metadata["error"]))
    for note in metadata.get("notes", []):
        lines.append(_kv("note", note))
    lines.append("")

    lines.append("[ GAMEASSEMBLY SECTIONS ]")
    sections = pe.get("sections", [])
    if sections:
        lines.append(f"  {'name':<10} {'rva':>10}  {'virtual':>10}  {'raw':>10}")
        for section in sections:
            lines.append(
                f"  {section.get('name', ''):<10} "
                f"0x{section.get('va', 0):08X}  "
                f"0x{section.get('vsize', 0):08X}  "
                f"0x{section.get('raw_size', 0):08X}"
            )
    else:
        lines.append("  (no sections read)")
    lines.append("")

    lines.append("[ IL2CPP EXPORTS ]")
    lines.append("  RVA = offset from the GameAssembly.dll image base.")
    lines.append("  Native function exports; class field offsets are in the next section.")
    lines.append(SUBRULE)
    if offsets:
        lines.append(f"  {'name':<52} {'rva':>10}")
        for entry in offsets:
            lines.append(f"  {entry.get('name', ''):<52} 0x{entry.get('rva', 0):08X}")
    else:
        lines.append("  (no il2cpp_* exports found)")
    lines.append("")

    fields = data.get("fields", {})
    lines.append("[ CLASS FIELD OFFSETS ]")
    if fields.get("available"):
        lines.append(_kv("registration", _hex(fields.get("registration_rva"))))
        lines.append(_kv("classes", f"{fields.get('class_count', 0):,}"))
        lines.append(_kv("fields", f"{fields.get('field_count', 0):,}"))
        if fields.get("class_count"):
            lines.append(_kv("full table", "field_offsets.tsv"))
        lines.append(
            "  Declared instance fields; offset is from the managed object pointer."
        )
        lines.append(
            "  Inherited fields are listed on the parent class, not repeated here."
        )
        for item in fields.get("highlights", []):
            namespace = item.get("namespace", "")
            name = item.get("name", "")
            full_name = f"{namespace}.{name}" if namespace else name
            lines.append("")
            lines.append(
                f"  {full_name}  (instance 0x{item.get('instance_size', 0):X})"
            )
            for field in item.get("fields", []):
                lines.append(
                    f"    {field.get('name', ''):<44} +0x{field.get('offset', 0):X}"
                )
    else:
        lines.append(_kv("error", _show(fields.get("error"))))
    lines.append("")

    lines.append("[ POSITION-INDEPENDENT FACTS ]")
    lines.append(
        "  Absolute address = GameAssembly.dll base + RVA. The base changes "
        "every session; the RVA does not."
    )
    lines.append("")

    notes = data.get("notes", [])
    if notes:
        lines.append("[ NOTES ]")
        for note in notes:
            lines.append(f"  - {note}")
        lines.append("")

    lines.append("End of dump.")
    return "\n".join(lines) + "\n"


def _cpp_constant(name: str) -> str:
    parts = [part for part in re.split(r"[^0-9A-Za-z]+", name) if part]
    if not parts:
        return ""
    candidate = "k" + "".join(part[:1].upper() + part[1:] for part in parts)
    candidate = candidate.replace("Il2cpp", "Il2Cpp")
    return candidate if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", candidate) else ""


def render_hpp(data: dict) -> str:
    tool = data.get("tool", {})
    game = data.get("game", {})
    gameassembly = data.get("files", {}).get("gameassembly", {})
    pe = gameassembly.get("pe", {})
    offsets = data.get("offsets", {}).get("il2cpp", [])

    lines = [
        "// ROB RUN offsets generated by the RobRun Offsets Dumper.",
        f"// generated: {_show(tool.get('generated_local'))}",
        f"// build tag: {_show(game.get('build_tag'))}",
        f"// GameAssembly.dll sha256: {_show(gameassembly.get('sha256'))}",
        "// RVA values are offsets from the GameAssembly.dll image base.",
        "// Add the runtime module base to get an absolute address.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace robrun::offsets {",
        "",
        f"inline constexpr std::uint32_t kGameAssemblyTimestamp = 0x{pe.get('timestamp', 0):08X};",
        f"inline constexpr std::uint32_t kSizeOfImage = 0x{pe.get('size_of_image', 0):08X};",
        "",
    ]
    seen: set[str] = set()
    emitted = 0
    for entry in offsets:
        name = entry.get("name", "")
        constant = _cpp_constant(name)
        if not constant or constant in seen:
            continue
        seen.add(constant)
        lines.append(f"inline constexpr std::uint32_t {constant} = 0x{entry.get('rva', 0):08X};  // {name}")
        emitted += 1
    if emitted == 0:
        lines.append("// no il2cpp_* exports were available for this build")
    lines += ["", "}  // namespace robrun::offsets", ""]
    return "\n".join(lines)


def render_json(data: dict) -> str:
    clean = dict(data)
    fields = clean.get("fields")
    if isinstance(fields, dict):
        summary = dict(fields)
        summary.pop("classes", None)
        clean["fields"] = summary
    return json.dumps(clean, indent=2, ensure_ascii=False) + "\n"


def _write_field_table(data: dict, folder: Path) -> Path | None:
    fields = data.get("fields") or {}
    classes = fields.get("classes") or []
    if not classes:
        return None
    lines = [
        "# ROB RUN declared instance field offsets",
        f"# build {_show(data.get('game', {}).get('build_tag'))}",
        "# class\tfield\toffset\tinstance_size\ttype_index",
    ]
    for item in classes:
        for field in item.fields:
            lines.append(
                f"{item.full_name}\t{field.name}\t0x{field.offset:X}\t"
                f"0x{item.instance_size:X}\t{item.index}"
            )
    path = folder / "field_offsets.tsv"
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    return path


def write_all(data: dict, folder: str | Path) -> list[Path]:
    target = Path(folder)
    target.mkdir(parents=True, exist_ok=True)
    report = target / "report.txt"
    offsets_json = target / "offsets.json"
    header = target / "il2cpp_offsets.hpp"
    report.write_text(render_text(data), encoding="utf-8", newline="\n")
    offsets_json.write_text(render_json(data), encoding="utf-8", newline="\n")
    header.write_text(render_hpp(data), encoding="utf-8", newline="\n")
    files = [report, offsets_json, header]
    table = _write_field_table(data, target)
    if table is not None:
        files.append(table)
    return files
