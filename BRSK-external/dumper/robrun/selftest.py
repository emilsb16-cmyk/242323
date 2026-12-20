# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Built-in checks. Run with: py -3 main.py --selftest."""

from __future__ import annotations

import json
import os
import shutil
import struct
import tempfile
from pathlib import Path

from . import dumper, il2cpp, metadata, pe, report, steam, tui, winproc
from . import console


def _check_pe() -> str:
    dll = Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32" / "kernel32.dll"
    info = pe.parse_pe(dll)
    names = {entry.name for entry in info.exports}
    if "CreateFileW" not in names:
        raise AssertionError("CreateFileW export is missing")
    if info.machine not in pe.MACHINE_NAMES:
        raise AssertionError(f"unexpected machine 0x{info.machine:X}")
    if not info.sections or not info.size_of_image:
        raise AssertionError("headers did not include sections or image size")
    return f"{len(info.exports)} exports, image 0x{info.size_of_image:X}"


def _check_pe_rejects(tmp: Path) -> str:
    junk = tmp / "junk.bin"
    junk.write_bytes(b"MZ" + b"\0" * 200)
    try:
        pe.parse_pe(junk)
    except pe.PEFormatError:
        return "junk file rejected"
    raise AssertionError("junk file was accepted as PE")


def _metadata_fixture(path: Path) -> None:
    names = metadata.SECTION_NAMES
    header_bytes = 8 + 12 * len(names)
    table = bytearray()
    for name in names:
        offset, size, count = header_bytes, 0, 0
        if name == "stringLiterals":
            size, count = 16, 2
        elif name == "typeDefinitions":
            offset, size, count = header_bytes + 16, 64, 2
        elif name == "methods":
            offset, size, count = header_bytes + 80, 40, 3
        table += struct.pack("<III", offset, size, count)
    path.write_bytes(
        struct.pack("<Ii", metadata.MAGIC, 39) + bytes(table) + b"\0" * 128
    )


def _check_metadata(tmp: Path) -> str:
    fixture = tmp / "global-metadata.dat"
    _metadata_fixture(fixture)
    header = metadata.read_metadata(fixture)
    if header.error:
        raise AssertionError(header.error)
    if header.version != 39 or not header.counted:
        raise AssertionError("version 39 was not detected as a counted table")
    if len(header.sections) != 31:
        raise AssertionError(f"expected 31 sections, got {len(header.sections)}")
    types = header.section("typeDefinitions")
    if types is None or types.count != 2:
        raise AssertionError("typeDefinitions count was not read")
    return f"v39, {len(header.sections)} sections, {types.count} type rows"


def _check_metadata_rejects(tmp: Path) -> str:
    bad = tmp / "bad-metadata.dat"
    bad.write_bytes(struct.pack("<Ii", 0xDEADBEEF, 39) + b"\0" * 128)
    header = metadata.read_metadata(bad)
    if "magic" not in header.error:
        raise AssertionError(f"bad magic was not reported: {header.error!r}")
    return "bad magic reported"


def _check_vdf() -> str:
    text = (
        '"libraryfolders"\n{\n'
        '  "0"\n  {\n    "path" "C:\\\\Program Files (x86)\\\\Steam"\n  }\n'
        '  "1"\n  {\n    "path" "D:\\\\SteamLibrary"\n  }\n}\n'
    )
    parsed = steam.parse_library_folders(text)
    if parsed != [r"C:\Program Files (x86)\Steam", r"D:\SteamLibrary"]:
        raise AssertionError(f"unexpected parse: {parsed!r}")
    return "2 libraries parsed"


def _check_desktop() -> str:
    path = dumper.desktop_dir()
    if not path.is_absolute() or not path.is_dir():
        raise AssertionError(f"desktop path is not usable: {path}")
    return str(path)


def _sample_data() -> dict:
    return {
        "tool": {
            "name": "RobRun Offsets Dumper",
            "version": "1.0.0",
            "generated_local": "2026-12-12 14:00:00",
            "generated_utc": "2026-12-12 12:00:00 UTC",
        },
        "host": {"os": "Windows", "arch": "AMD64", "python": "3.14", "admin": "no"},
        "game": {
            "name": "ROB RUN",
            "install_dir": r"C:\Games\ROB RUN",
            "exe": r"C:\Games\ROB RUN\ROB RUN.exe",
            "exe_name": "ROB RUN.exe",
            "steam_app_id": "4262460",
            "steam_build_id": "27093471",
            "unity_version": "6000.3.29.0",
            "build_tag": "GA-6AF2C76F-12345678",
            "metadata_path": r"C:\Games\ROB RUN\ROB RUN_Data\il2cpp_data\Metadata\global-metadata.dat",
        },
        "process": {
            "state": "not running",
            "pid": 0,
            "image": "",
            "arch": "",
            "module_base": 0,
            "module_size": 0,
            "notes": [],
        },
        "files": {
            "gameassembly": {
                "path": r"C:\Games\ROB RUN\GameAssembly.dll",
                "exists": True,
                "size": 154000000,
                "sha256": "ab" * 32,
                "version": "",
                "error": "",
                "pe": {
                    "machine": "x64",
                    "timestamp": 0x6AF2C76F,
                    "timestamp_utc": "2026-11-10 00:00:00 UTC",
                    "image_base": 0x180000000,
                    "entry_rva": 0x1000,
                    "size_of_image": 0x8FC9000,
                    "sections": [
                        {"name": ".text", "va": 0x1000, "vsize": 0x800000, "raw_size": 0x800000}
                    ],
                },
                "exports": [
                    {"name": "il2cpp_domain_get", "ordinal": 1, "rva": 0x1234, "forwarder": ""}
                ],
            },
            "unityplayer": {"path": "", "exists": False, "error": "file not found", "exports": []},
            "executable": {"path": "", "exists": False, "error": "file not found", "exports": []},
        },
        "metadata": {
            "path": "x",
            "version": 39,
            "header_bytes": 380,
            "counted": True,
            "error": "",
            "notes": [],
            "sections": [],
            "counts": {"typeDefinitions": 2, "methods": 3},
        },
        "offsets": {"il2cpp": [{"name": "il2cpp_domain_get", "rva": 0x1234}]},
        "notes": ["fixture"],
    }


def _check_report(tmp: Path) -> str:
    data = _sample_data()
    folder = tmp / "dump"
    files = report.write_all(data, folder)
    if len(files) != 3 or not all(path.is_file() and path.stat().st_size for path in files):
        raise AssertionError("report files were not written")
    text = (folder / "report.txt").read_text(encoding="utf-8")
    if "IL2CPP EXPORTS" not in text or "il2cpp_domain_get" not in text:
        raise AssertionError("report text is missing the export table")
    parsed = json.loads((folder / "offsets.json").read_text(encoding="utf-8"))
    if parsed["game"]["steam_build_id"] != "27093471":
        raise AssertionError("json round-trip lost data")
    header = (folder / "il2cpp_offsets.hpp").read_text(encoding="utf-8")
    if "kIl2CppDomainGet" not in header:
        raise AssertionError("C++ header is missing the constant")
    return "3 files written"


def _check_field_filter() -> str:
    names = ["a", "b", "c", "d", "e"]
    offsets = [0x10, 0x18, 0x18, 0x08, 0x20]
    sizes = [8, 8, 8, 4, 1]
    kept = il2cpp.filter_instance_fields(names, offsets, sizes, 0x20)
    result = [(field.name, field.offset) for field in kept]
    if result != [("a", 0x10), ("b", 0x18)]:
        raise AssertionError(f"unexpected filter result: {result}")
    return "const/static and overlapping entries filtered"


def _check_pipeline(tmp: Path) -> str:
    game = tmp / "ROB RUN"
    game.mkdir()
    dll = Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32" / "kernel32.dll"
    shutil.copyfile(dll, game / "GameAssembly.dll")
    shutil.copyfile(dll, game / "UnityPlayer.dll")
    shutil.copyfile(dll, game / "ROB RUN.exe")
    meta_dir = game / "ROB RUN_Data" / "il2cpp_data" / "Metadata"
    meta_dir.mkdir(parents=True)
    _metadata_fixture(meta_dir / "global-metadata.dat")

    install = steam.build_install(game, source="test fixture")
    if install is None:
        raise AssertionError("build_install did not accept the fixture folder")
    result = dumper.dump(
        {"process_names": ["__robrun_selftest_missing__"]},
        install,
        out_dir=tmp / "out",
    )
    names = {path.name for path in result.files}
    if not {"report.txt", "offsets.json", "il2cpp_offsets.hpp"} <= names:
        raise AssertionError("pipeline file list is wrong")
    text = (result.folder / "report.txt").read_text(encoding="utf-8")
    if "GAMEASSEMBLY SECTIONS" not in text or "not running" not in text:
        raise AssertionError("pipeline report is incomplete")
    return "full dump pipeline wrote 3 files"


def _check_tui() -> str:
    short = tui.State()
    long_install = steam.Install(
        install_dir="C:\\" + "very long folder name\\" * 12,
        build_id="27093471",
        source="steam library",
    )
    long_state = tui.State(install=long_install)
    for state in (short, long_state):
        screen = tui.render_screen(state)
        lines = screen.splitlines()
        bad = [line for line in lines if len(line) != tui.WIDTH]
        if bad:
            raise AssertionError(f"frame line width {len(bad[0])} != {tui.WIDTH}")
        if any(ord(char) > 126 for char in screen):
            raise AssertionError("frame contains a non-ASCII character")
        if "[1]" not in screen or "[2]" not in screen:
            raise AssertionError("menu options are missing")
    return "frame is 78 columns and ASCII only"


def _check_process_api() -> str:
    target = winproc.find_process(["explorer.exe"])
    if target is None:
        return "skipped: explorer.exe not running"
    info = winproc.process_info(target.pid)
    if not info.running or not info.path:
        raise AssertionError("could not read the explorer.exe path")
    return f"pid {target.pid} path read"


def _check_config(tmp: Path) -> str:
    path = tmp / "config.json"
    path.write_text('{"game_dir": "C:/Games/ROB RUN", "app_id": "4262460"}', encoding="utf-8")
    config = dumper.load_config(path)
    if config["game_dir"] != "C:/Games/ROB RUN":
        raise AssertionError("config value was not loaded")
    if config["process_names"] != ["ROB RUN.exe"]:
        raise AssertionError("defaults were lost")
    return "config merged with defaults"


def run() -> int:
    console.set_enabled(False)
    results: list[tuple[bool, str, str]] = []

    def check(name, function):
        try:
            detail = function()
        except Exception as exc:  # self-test must report, not crash
            results.append((False, name, f"{type(exc).__name__}: {exc}"))
        else:
            results.append((True, name, detail or "ok"))

    with tempfile.TemporaryDirectory(prefix="robrun_selftest_") as temp:
        tmp = Path(temp)
        check("pe: parse kernel32.dll", _check_pe)
        check("pe: reject junk", lambda: _check_pe_rejects(tmp))
        check("metadata: v39 header", lambda: _check_metadata(tmp))
        check("metadata: bad magic", lambda: _check_metadata_rejects(tmp))
        check("steam: vdf parser", _check_vdf)
        check("desktop: known folder", _check_desktop)
        check("report: text/json/hpp", lambda: _check_report(tmp))
        check("fields: instance filter", _check_field_filter)
        check("dump: full pipeline", lambda: _check_pipeline(tmp))
        check("tui: frame shape", _check_tui)
        check("process: toolhelp read", _check_process_api)
        check("config: defaults", lambda: _check_config(tmp))

    width = max(len(name) for _, name, _ in results)
    print("ROB RUN offsets dumper :: self-test")
    print("=" * 72)
    for ok, name, detail in results:
        mark = "PASS" if ok else "FAIL"
        print(f"  [{mark}] {name:<{width}}  {detail}")
    failed = sum(1 for ok, _, _ in results if not ok)
    print("=" * 72)
    if failed:
        print(f"  {failed} of {len(results)} checks failed")
        return 1
    print(f"  all {len(results)} checks passed")
    return 0
