# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""ASCII menu: one dump option, one close option."""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path

from . import __version__, console, dumper, steam, winproc

WIDTH = 78
INNER = WIDTH - 2


def _fit(text: str) -> str:
    if len(text) > INNER:
        text = console.truncate_middle(text, INNER)
    return text.ljust(INNER)


def _row(text: str = "") -> str:
    body = ("  " + text) if text else ""
    return "|" + _fit(body) + "|"


def _title_row(left: str, right: str) -> str:
    if len(left) + len(right) + 1 > INNER:
        left = left[: max(1, INNER - len(right) - 1)]
    padding = " " * (INNER - len(left) - len(right))
    return "|" + left + padding + right + "|"


def _rule(char: str = "=") -> str:
    return "+" + char * INNER + "+"


@dataclass(slots=True)
class State:
    install: steam.Install | None = None
    process: winproc.ProcessInfo | None = None
    metadata_version: int | None = None
    metadata_error: str = ""
    last_dump: Path | None = None


def render_screen(state: State) -> str:
    lines = [
        _rule("="),
        _title_row("  ROB RUN :: OFFSETS DUMPER", f"v{__version__}  "),
        _rule("="),
        _row(),
    ]

    if state.install is not None:
        install = state.install
        lines.append(_row(f"install   {install.install_dir}"))
        build = f"steam {install.build_id}" if install.build_id else "steam build unknown"
        lines.append(_row(f"build     {build}   source {install.source or 'folder'}"))
        if state.metadata_version is not None:
            meta = f"v{state.metadata_version}"
            if state.metadata_error:
                meta += "  header warning"
            lines.append(_row(f"metadata  {meta}"))
        else:
            lines.append(_row("metadata  not found"))
    else:
        lines.append(_row("install   ROB RUN not found"))
        lines.append(_row("hint      press 1 to enter the game folder"))

    if state.process is not None and state.process.running:
        arch = f"  {state.process.arch}" if state.process.arch else ""
        lines.append(_row(f"process   running  pid {state.process.pid}{arch}"))
    else:
        lines.append(_row("process   not running"))

    if state.last_dump is not None:
        lines.append(_row(f"last dump {state.last_dump}"))
    else:
        lines.append(_row("last dump none"))

    lines.extend(
        [
            _row(),
            _rule("-"),
            _row(),
            _row("[1]  dump offsets"),
            _row("[2]  close"),
            _row(),
            _rule("-"),
        ]
    )
    return "\n".join(lines)


def probe(config: dict) -> State:
    detected = dumper.detect(config)
    return State(
        install=detected.install,
        process=detected.process,
        metadata_version=detected.metadata_version,
        metadata_error=detected.metadata_error,
    )


def _save_config(path: Path, config: dict) -> None:
    try:
        path.write_text(json.dumps(config, indent=2) + "\n", encoding="utf-8")
    except OSError:
        pass


def _dump_screen(config: dict, install: steam.Install) -> None:
    print(console.clear_home())
    print(console.tint(console.CYAN, "  ROB RUN :: OFFSETS DUMP"))
    print("  " + "-" * 40)
    out_dir = config.get("dump_dir") or None
    try:
        result = dumper.dump(
            config,
            install,
            progress=lambda text: print(f"  ... {text}", flush=True),
            out_dir=out_dir,
        )
    except dumper.DumpError as exc:
        print(console.tint(console.RED, f"\n  [x] {exc}"))
        if exc.hint:
            print(f"      {exc.hint}")
    except Exception as exc:
        print(console.tint(console.RED, f"\n  [x] {type(exc).__name__}: {exc}"))
    else:
        print(console.tint(console.GREEN, "\n  [ok] dump complete"))
        print(f"       folder  {result.folder}")
        for file in result.files:
            print(f"       file    {file.name}")
        print(f"\n  open {result.folder} and start with report.txt")
    print("\n  press any key to return")
    console.read_key()


def run(config: dict, config_path: Path) -> None:
    console.hide_cursor()
    last_dump: Path | None = None
    try:
        while True:
            state = probe(config)
            state.last_dump = last_dump
            print(console.clear_home() + render_screen(state), end="")
            print("\n  select [1-2] > ", end="", flush=True)
            key = console.read_key()
            print()

            if key in ("2", "\x03", "\x1b"):
                break
            if key != "1":
                continue

            if state.install is None:
                print("  ROB RUN folder (blank cancels): ", end="", flush=True)
                try:
                    entered = input()
                except (EOFError, KeyboardInterrupt):
                    break
                entered = entered.strip().strip('"')
                if entered:
                    config["game_dir"] = entered
                    _save_config(config_path, config)
                continue

            _dump_screen(config, state.install)
            last_dump = _latest_dump(config)
    except KeyboardInterrupt:
        pass
    finally:
        console.show_cursor()
        print(console.tint(console.GREY, "  closed."))


def _latest_dump(config: dict) -> Path | None:
    base = Path(config.get("dump_dir") or dumper.desktop_dir())
    try:
        folders = sorted(
            (path for path in base.glob("RobRun_offsets_*") if path.is_dir()),
            key=lambda path: path.name,
        )
    except OSError:
        return None
    return folders[-1] if folders else None