# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Collect build facts, modules and IL2CPP export offsets, then write a dump."""

from __future__ import annotations

import ctypes
import datetime as _dt
import json
import platform
import struct
from ctypes import wintypes
from dataclasses import dataclass
from pathlib import Path

from . import __version__, steam, winproc
from . import il2cpp as il2cpp_mod
from . import metadata as meta_mod
from . import pe as pe_mod
from . import report as report_mod
from dataclasses import asdict


class DumpError(RuntimeError):
    def __init__(self, message: str, hint: str = "") -> None:
        super().__init__(message)
        self.hint = hint


@dataclass(slots=True)
class DumpResult:
    folder: Path
    files: list[Path]


@dataclass(slots=True)
class DetectState:
    install: steam.Install | None = None
    process: winproc.ProcessInfo | None = None
    metadata_version: int | None = None
    metadata_error: str = ""


class _GUID(ctypes.Structure):
    _fields_ = [
        ("Data1", wintypes.DWORD),
        ("Data2", wintypes.WORD),
        ("Data3", wintypes.WORD),
        ("Data4", ctypes.c_ubyte * 8),
    ]


def desktop_dir() -> Path:
    """The real Desktop path, including OneDrive redirection."""
    try:
        shell32 = ctypes.WinDLL("shell32", use_last_error=True)
        ole32 = ctypes.WinDLL("ole32")
        guid = _GUID(
            0xB4BFCC3A,
            0xDB2C,
            0x424C,
            (ctypes.c_ubyte * 8)(0xB0, 0x29, 0x7F, 0xE9, 0x9A, 0x87, 0xC6, 0x41),
        )
        shell32.SHGetKnownFolderPath.argtypes = [
            ctypes.POINTER(_GUID),
            wintypes.DWORD,
            wintypes.HANDLE,
            ctypes.POINTER(ctypes.c_wchar_p),
        ]
        shell32.SHGetKnownFolderPath.restype = ctypes.c_long
        ole32.CoTaskMemFree.argtypes = [ctypes.c_void_p]
        pointer = ctypes.c_wchar_p()
        result = shell32.SHGetKnownFolderPath(
            ctypes.byref(guid), 0, None, ctypes.byref(pointer)
        )
        if result == 0 and pointer.value:
            path = Path(pointer.value)
            ole32.CoTaskMemFree(ctypes.cast(pointer, ctypes.c_void_p))
            if path.is_dir():
                return path
    except (OSError, AttributeError):
        pass
    return Path.home() / "Desktop"


def _utc(timestamp: int) -> str:
    if not timestamp:
        return ""
    try:
        return _dt.datetime.fromtimestamp(
            timestamp, _dt.timezone.utc
        ).strftime("%Y-%m-%d %H:%M:%S UTC")
    except (OverflowError, OSError, ValueError):
        return ""


def _file_record(path: str, with_exports: bool = False) -> dict:
    record = {
        "path": path or "",
        "exists": False,
        "size": 0,
        "sha256": "",
        "version": "",
        "error": "",
        "pe": {},
        "exports": [],
    }
    if not path:
        record["error"] = "not configured"
        return record
    file_path = Path(path)
    if not file_path.is_file():
        record["error"] = "file not found"
        return record
    record["exists"] = True
    try:
        record["size"] = file_path.stat().st_size
        record["sha256"] = pe_mod.sha256_file(file_path)
        record["version"] = pe_mod.file_version(file_path)
        info = pe_mod.parse_pe(file_path)
        record["pe"] = {
            "machine": info.machine_name,
            "timestamp": info.timestamp,
            "timestamp_utc": _utc(info.timestamp),
            "image_base": info.image_base,
            "entry_rva": info.entry_rva,
            "size_of_image": info.size_of_image,
            "checksum": info.checksum,
            "is_64": info.is_64,
            "sections": [
                {
                    "name": section.name,
                    "va": section.va,
                    "vsize": section.vsize,
                    "raw_offset": section.raw_offset,
                    "raw_size": section.raw_size,
                }
                for section in info.sections
            ],
        }
        if with_exports:
            record["exports"] = [
                {
                    "name": export.name,
                    "ordinal": export.ordinal,
                    "rva": export.rva,
                    "forwarder": export.forwarder,
                }
                for export in info.exports
            ]
    except (OSError, ValueError, struct.error) as exc:
        record["error"] = f"{type(exc).__name__}: {exc}"
    return record


def _metadata_record(path: str) -> dict:
    record = {
        "path": path or "",
        "exists": False,
        "file_size": 0,
        "version": None,
        "header_bytes": 0,
        "counted": False,
        "sections": [],
        "counts": {},
        "error": "",
        "notes": [],
    }
    if not path:
        record["error"] = "not configured"
        return record
    if not Path(path).is_file():
        record["error"] = "file not found"
        return record
    record["exists"] = True
    try:
        header = meta_mod.read_metadata(path)
    except OSError as exc:
        record["error"] = f"{type(exc).__name__}: {exc}"
        return record
    record.update(
        {
            "file_size": header.file_size,
            "version": header.version,
            "header_bytes": header.header_bytes,
            "counted": header.counted,
            "sections": [
                {
                    "name": section.name,
                    "offset": section.offset,
                    "size": section.size,
                    "count": section.count,
                }
                for section in header.sections
            ],
            "counts": header.counts(),
            "error": header.error,
            "notes": header.notes,
        }
    )
    return record


def detect(config: dict) -> DetectState:
    target = winproc.find_process(config.get("process_names") or ["ROB RUN.exe"])
    process = winproc.process_info(target.pid) if target is not None else None
    if process is not None and target is not None:
        process.exe = target.exe
    install = steam.locate_install(config, process.path if process else "")

    version: int | None = None
    error = ""
    if install is not None and install.metadata:
        try:
            header = meta_mod.read_metadata(install.metadata)
            version = header.version
            error = header.error
        except OSError as exc:
            error = str(exc)
    return DetectState(
        install=install, process=process, metadata_version=version, metadata_error=error
    )


def collect(
    config: dict,
    install: steam.Install | None = None,
    progress=None,
) -> dict:
    log = progress if progress is not None else (lambda _text: None)
    notes: list[str] = []
    now = _dt.datetime.now()

    log("reading host information")
    host = {
        "os": platform.platform(),
        "arch": platform.machine(),
        "python": platform.python_version(),
        "admin": "yes" if winproc.is_admin() else "no",
    }

    log("scanning the process table")
    target = winproc.find_process(config.get("process_names") or ["ROB RUN.exe"])
    process = {
        "state": "not running",
        "pid": 0,
        "image": "",
        "path": "",
        "arch": "",
        "module_base": 0,
        "module_size": 0,
        "module_path": "",
        "notes": [],
    }
    running: winproc.ProcessInfo | None = None
    if target is not None:
        running = winproc.process_info(target.pid)
        running.exe = target.exe
        process.update(
            {
                "state": "running",
                "pid": target.pid,
                "image": running.exe,
                "path": running.path,
                "arch": running.arch,
            }
        )
        process["notes"].extend(running.notes)

        log("reading process modules")
        module, module_error = winproc.module_info(
            target.pid, [config.get("code_module") or "GameAssembly.dll"]
        )
        if module is not None:
            process.update(
                module_base=module.base,
                module_size=module.size,
                module_path=module.path,
            )
        elif module_error:
            process["notes"].append(module_error)
            notes.append(
                "could not read the module list; an anti-cheat may deny handle access"
            )
    else:
        notes.append("game is not running; the dump used on-disk files only")

    if install is None:
        log("locating the ROB RUN install")
        install = steam.locate_install(config, running.path if running else "")
    if install is None:
        raise DumpError(
            "ROB RUN install not found",
            "Check game_dir in config.json (clear it to use Steam detection) or pass --game-dir.",
        )

    notes.extend(install.notes)

    log("hashing and parsing GameAssembly.dll")
    gameassembly = _file_record(install.gameassembly, with_exports=True)
    log("hashing and parsing UnityPlayer.dll")
    unityplayer = _file_record(install.unityplayer, with_exports=True)
    log("hashing and parsing the game executable")
    executable = _file_record(install.exe, with_exports=False)
    log("reading global-metadata.dat")
    metadata = _metadata_record(install.metadata)

    log("resolving IL2CPP class field offsets")
    if install.gameassembly and install.metadata:
        field_result = il2cpp_mod.extract(install.gameassembly, install.metadata)
    else:
        field_result = il2cpp_mod.FieldResult(
            error="GameAssembly.dll or global-metadata.dat is missing"
        )
    field_offsets = {
        "available": field_result.available,
        "error": field_result.error,
        "registration_rva": field_result.registration_rva,
        "type_count": field_result.type_count,
        "class_count": field_result.class_count,
        "field_count": field_result.field_count,
        "highlights": [asdict(item) for item in field_result.highlights],
        "classes": field_result.classes,
    }
    if field_result.error:
        notes.append(f"field offsets: {field_result.error}")

    if gameassembly.get("error"):
        notes.append(f"GameAssembly.dll: {gameassembly['error']}")
    if unityplayer.get("error"):
        notes.append(f"UnityPlayer.dll: {unityplayer['error']}")
    if metadata.get("error"):
        notes.append(f"metadata: {metadata['error']}")

    unity_version = unityplayer.get("version") or gameassembly.get("version") or ""
    stamp = gameassembly.get("pe", {}).get("timestamp", 0)
    build_tag = f"GA-{stamp:08X}-{(gameassembly.get('sha256') or 'unknown')[:8]}"

    il2cpp = [
        entry
        for entry in gameassembly.get("exports", [])
        if str(entry.get("name", "")).startswith("il2cpp_")
    ]
    il2cpp.sort(key=lambda entry: entry["name"].lower())
    if not il2cpp and not gameassembly.get("error"):
        notes.append(
            "no il2cpp_* exports found; the module may be packed or not GameAssembly.dll"
        )

    return {
        "tool": {
            "name": "RobRun Offsets Dumper",
            "version": __version__,
            "generated_local": now.strftime("%Y-%m-%d %H:%M:%S"),
            "generated_utc": _utc(int(now.timestamp())),
        },
        "host": host,
        "game": {
            "name": install.name or "ROB RUN",
            "install_dir": install.install_dir,
            "exe": install.exe,
            "exe_name": install.exe_name,
            "steam_app_id": install.app_id,
            "steam_build_id": install.build_id,
            "unity_version": unity_version,
            "build_tag": build_tag,
            "metadata_path": install.metadata,
            "source": install.source,
        },
        "process": process,
        "files": {
            "gameassembly": gameassembly,
            "unityplayer": unityplayer,
            "executable": executable,
        },
        "metadata": metadata,
        "fields": field_offsets,
        "offsets": {"rva_basis": "GameAssembly.dll", "il2cpp": il2cpp},
        "notes": notes,
    }


def dump(
    config: dict,
    install: steam.Install | None = None,
    progress=None,
    out_dir: str | Path | None = None,
) -> DumpResult:
    data = collect(config, install, progress)
    base = Path(out_dir) if out_dir else desktop_dir()
    try:
        base.mkdir(parents=True, exist_ok=True)
    except OSError as exc:
        raise DumpError(f"cannot create output folder: {base}", str(exc)) from exc

    stamp = _dt.datetime.now().strftime("%Y%m%d_%H%M%S")
    folder = base / f"RobRun_offsets_{stamp}"
    counter = 1
    while folder.exists():
        counter += 1
        folder = base / f"RobRun_offsets_{stamp}_{counter}"

    try:
        folder.mkdir(parents=False)
        files = report_mod.write_all(data, folder)
    except OSError as exc:
        raise DumpError(f"cannot write the dump to {folder}", str(exc)) from exc
    return DumpResult(folder=folder, files=files)


def load_config(path: str | Path) -> dict:
    """Read config defaults from a JSON file; bad files are ignored."""
    defaults = {
        "app_id": steam.DEFAULT_APP_ID,
        "process_names": ["ROB RUN.exe"],
        "code_module": "GameAssembly.dll",
        "game_dir": "",
        "dump_dir": "",
    }
    try:
        raw = json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return defaults
    if not isinstance(raw, dict):
        return defaults
    for key in defaults:
        if key in raw:
            defaults[key] = raw[key]
    return defaults
