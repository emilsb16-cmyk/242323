# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Read-only process and module inspection with the Windows Toolhelp API.

No write access is requested. If an anti-cheat blocks the handle, the caller
gets a note instead of an exception and the static dump still runs.
"""

from __future__ import annotations

import ctypes
from ctypes import wintypes
from dataclasses import dataclass, field

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)

TH32CS_SNAPPROCESS = 0x00000002
TH32CS_SNAPMODULE = 0x00000008
TH32CS_SNAPMODULE32 = 0x00000010
PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
PROCESS_VM_READ = 0x0010
MAX_PATH = 260
INVALID_HANDLE_VALUE = ctypes.c_void_p(-1).value
ULONG_PTR = ctypes.c_size_t


class PROCESSENTRY32W(ctypes.Structure):
    _fields_ = [
        ("dwSize", wintypes.DWORD),
        ("cntUsage", wintypes.DWORD),
        ("th32ProcessID", wintypes.DWORD),
        ("th32DefaultHeapID", ULONG_PTR),
        ("th32ModuleID", wintypes.DWORD),
        ("cntThreads", wintypes.DWORD),
        ("th32ParentProcessID", wintypes.DWORD),
        ("pcPriClassBase", wintypes.LONG),
        ("dwFlags", wintypes.DWORD),
        ("szExeFile", wintypes.WCHAR * MAX_PATH),
    ]


class MODULEENTRY32W(ctypes.Structure):
    _fields_ = [
        ("dwSize", wintypes.DWORD),
        ("th32ModuleID", wintypes.DWORD),
        ("th32ProcessID", wintypes.DWORD),
        ("GlblcntUsage", wintypes.DWORD),
        ("ProccntUsage", wintypes.DWORD),
        ("modBaseAddr", ctypes.c_void_p),
        ("modBaseSize", wintypes.DWORD),
        ("hModule", wintypes.HMODULE),
        ("szModule", wintypes.WCHAR * 256),
        ("szExePath", wintypes.WCHAR * MAX_PATH),
    ]


kernel32.CreateToolhelp32Snapshot.argtypes = [wintypes.DWORD, wintypes.DWORD]
kernel32.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
kernel32.Process32FirstW.argtypes = [wintypes.HANDLE, ctypes.POINTER(PROCESSENTRY32W)]
kernel32.Process32FirstW.restype = wintypes.BOOL
kernel32.Process32NextW.argtypes = [wintypes.HANDLE, ctypes.POINTER(PROCESSENTRY32W)]
kernel32.Process32NextW.restype = wintypes.BOOL
kernel32.Module32FirstW.argtypes = [wintypes.HANDLE, ctypes.POINTER(MODULEENTRY32W)]
kernel32.Module32FirstW.restype = wintypes.BOOL
kernel32.Module32NextW.argtypes = [wintypes.HANDLE, ctypes.POINTER(MODULEENTRY32W)]
kernel32.Module32NextW.restype = wintypes.BOOL
kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
kernel32.CloseHandle.restype = wintypes.BOOL
kernel32.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
kernel32.OpenProcess.restype = wintypes.HANDLE
kernel32.QueryFullProcessImageNameW.argtypes = [
    wintypes.HANDLE,
    wintypes.DWORD,
    wintypes.LPWSTR,
    ctypes.POINTER(wintypes.DWORD),
]
kernel32.QueryFullProcessImageNameW.restype = wintypes.BOOL


@dataclass(slots=True)
class Target:
    pid: int
    exe: str


@dataclass(slots=True)
class ProcessInfo:
    running: bool = False
    pid: int = 0
    exe: str = ""
    path: str = ""
    arch: str = ""
    notes: list[str] = field(default_factory=list)


@dataclass(slots=True)
class ModuleInfo:
    name: str
    base: int
    size: int
    path: str


def _error_text(code: int) -> str:
    try:
        return ctypes.FormatError(code).strip()
    except (OSError, ValueError):
        return f"error {code}"


def _basename(value: str) -> str:
    return value.replace("/", "\\").rsplit("\\", 1)[-1].lower()


def find_process(names: list[str] | tuple[str, ...]) -> Target | None:
    """First running process whose image name matches one of the names."""
    wanted = set()
    for name in names:
        if not name:
            continue
        wanted.add(name.lower())
        if not name.lower().endswith(".exe"):
            wanted.add(name.lower() + ".exe")
    if not wanted:
        return None

    snapshot = kernel32.CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)
    if snapshot == INVALID_HANDLE_VALUE or not snapshot:
        return None
    try:
        entry = PROCESSENTRY32W()
        entry.dwSize = ctypes.sizeof(PROCESSENTRY32W)
        ok = kernel32.Process32FirstW(snapshot, ctypes.byref(entry))
        while ok:
            exe = entry.szExeFile
            if exe.lower() in wanted and entry.th32ProcessID not in (0, 4):
                return Target(pid=int(entry.th32ProcessID), exe=exe)
            ok = kernel32.Process32NextW(snapshot, ctypes.byref(entry))
        return None
    finally:
        kernel32.CloseHandle(snapshot)


def process_info(pid: int) -> ProcessInfo:
    info = ProcessInfo(running=True, pid=pid)
    handle = kernel32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, False, pid)
    if not handle:
        code = ctypes.get_last_error()
        info.notes.append(f"OpenProcess failed: {_error_text(code)}")
        return info
    try:
        buffer = ctypes.create_unicode_buffer(32768)
        size = wintypes.DWORD(len(buffer))
        if kernel32.QueryFullProcessImageNameW(handle, 0, buffer, ctypes.byref(size)):
            info.path = buffer.value
            if not info.exe:
                info.exe = _basename(info.path)
        info.arch = _architecture(handle)
    finally:
        kernel32.CloseHandle(handle)
    return info


def _architecture(handle: int) -> str:
    try:
        kernel32.IsWow64Process2.argtypes = [
            wintypes.HANDLE,
            ctypes.POINTER(wintypes.USHORT),
            ctypes.POINTER(wintypes.USHORT),
        ]
        kernel32.IsWow64Process2.restype = wintypes.BOOL
        process_machine = wintypes.USHORT()
        native_machine = wintypes.USHORT()
        if kernel32.IsWow64Process2(handle, ctypes.byref(process_machine), ctypes.byref(native_machine)):
            if process_machine.value != 0:
                return "x86 (wow64)"
            return {0x8664: "x64", 0xAA64: "arm64", 0x14C: "x86", 0: "unknown"}.get(
                native_machine.value, f"machine 0x{native_machine.value:04X}"
            )
    except AttributeError:
        pass
    try:
        wow64 = wintypes.BOOL()
        if kernel32.IsWow64Process(handle, ctypes.byref(wow64)):
            return "x86 (wow64)" if wow64.value else "x64"
    except AttributeError:
        pass
    return "unknown"


def module_info(pid: int, names: list[str] | tuple[str, ...]) -> tuple[ModuleInfo | None, str]:
    """Return the named module of the process, or (None, reason)."""
    wanted = {name.lower() for name in names if name}
    if not wanted:
        return None, "no module names configured"

    snapshot = kernel32.CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid)
    if snapshot == INVALID_HANDLE_VALUE or not snapshot:
        code = ctypes.get_last_error()
        return None, f"module snapshot failed: {_error_text(code)} (anti-cheat can block this)"
    try:
        entry = MODULEENTRY32W()
        entry.dwSize = ctypes.sizeof(MODULEENTRY32W)
        ok = kernel32.Module32FirstW(snapshot, ctypes.byref(entry))
        while ok:
            if entry.szModule.lower() in wanted:
                base = int(entry.modBaseAddr or 0)
                return (
                    ModuleInfo(
                        name=entry.szModule,
                        base=base,
                        size=int(entry.modBaseSize),
                        path=entry.szExePath,
                    ),
                    "",
                )
            ok = kernel32.Module32NextW(snapshot, ctypes.byref(entry))
    finally:
        kernel32.CloseHandle(snapshot)
    return None, f"module not found: {', '.join(sorted(wanted))}"


def is_admin() -> bool:
    try:
        shell32 = ctypes.WinDLL("shell32", use_last_error=True)
        shell32.IsUserAnAdmin.argtypes = []
        shell32.IsUserAnAdmin.restype = wintypes.BOOL
        return bool(shell32.IsUserAnAdmin())
    except OSError:
        return False
