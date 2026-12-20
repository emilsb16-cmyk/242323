# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Console helpers: ANSI colours, ASCII-safe width tools, raw key input."""

from __future__ import annotations

import ctypes
import os
import sys

RESET = "\x1b[0m"
BOLD = "\x1b[1m"
DIM = "\x1b[2m"
RED = "\x1b[91m"
GREEN = "\x1b[92m"
YELLOW = "\x1b[93m"
CYAN = "\x1b[96m"
GREY = "\x1b[90m"

_enabled = False
_vt = False


def enable_vt() -> bool:
    """Turn on ANSI escape processing for the current console."""
    if os.name != "nt":
        return True
    try:
        kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel32.GetStdHandle.argtypes = [ctypes.c_uint32]
        kernel32.GetStdHandle.restype = ctypes.c_void_p
        kernel32.GetConsoleMode.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
        kernel32.GetConsoleMode.restype = ctypes.c_int
        kernel32.SetConsoleMode.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
        kernel32.SetConsoleMode.restype = ctypes.c_int

        handle = kernel32.GetStdHandle(0xFFFFFFF5)  # STD_OUTPUT_HANDLE
        if not handle:
            return False
        mode = ctypes.c_uint32()
        if not kernel32.GetConsoleMode(handle, ctypes.byref(mode)):
            return False
        return bool(kernel32.SetConsoleMode(handle, mode.value | 0x0004))
    except OSError:
        return False


def init() -> bool:
    global _vt
    _vt = enable_vt()
    return _vt


def vt_ready() -> bool:
    return _vt


def set_enabled(value: bool) -> None:
    global _enabled
    _enabled = bool(value)


def tint(code: str, text: str) -> str:
    return f"{code}{text}{RESET}" if _enabled else text


def clear_home() -> str:
    if _vt:
        return "\x1b[2J\x1b[H"
    if os.name == "nt" and sys.stdout.isatty():
        os.system("cls")
    return ""


def hide_cursor() -> None:
    if _vt:
        sys.stdout.write("\x1b[?25l")
        sys.stdout.flush()


def show_cursor() -> None:
    if _vt:
        sys.stdout.write("\x1b[?25h")
        sys.stdout.flush()


def read_key() -> str:
    """One key without Enter. Returns '' for special keys; Ctrl-C as '\\x03'."""
    if os.name == "nt":
        import msvcrt

        char = msvcrt.getwch()
        if char in ("\x00", "\xe0"):
            msvcrt.getwch()
            return ""
        return char
    return sys.stdin.read(1)


def truncate_middle(text: str, width: int) -> str:
    """Shorten text with '...' while keeping both ends."""
    if width <= 0:
        return ""
    if len(text) <= width:
        return text
    if width < 10:
        return text[:width]
    left = (width - 3) // 2
    right = width - 3 - left
    return text[:left] + "..." + text[-right:]
