# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

#!/usr/bin/env python3
"""ROB RUN offsets dumper - entry point.

Usage:
    run.bat                 menu
    run.bat --dump          write a dump without the menu
    run.bat --selftest      check the parser and report code
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from robrun import __version__, console, dumper, selftest, tui

BASE_DIR = (
    Path(sys.executable).resolve().parent
    if getattr(sys, "frozen", False)
    else Path(__file__).resolve().parent
)
CONFIG_PATH = BASE_DIR / "config.json"


def main(argv: list[str] | None = None) -> int:
    try:
        sys.stdout.reconfigure(errors="replace")
    except (AttributeError, ValueError):
        pass

    parser = argparse.ArgumentParser(
        prog="main.py", description="ROB RUN offsets dumper"
    )
    parser.add_argument("--dump", action="store_true", help="write a dump without the menu")
    parser.add_argument("--preview", action="store_true", help="print the menu once and exit")
    parser.add_argument("--selftest", action="store_true", help="run the built-in checks")
    parser.add_argument("--game-dir", default="", help="ROB RUN install folder")
    parser.add_argument("--out", default="", help="output base folder (default: Desktop)")
    parser.add_argument("--no-color", action="store_true", help="disable ANSI colour")
    parser.add_argument("--version", action="version", version=f"robrun-dumper {__version__}")
    args = parser.parse_args(argv)

    console.init()
    console.set_enabled(
        bool(sys.stdout.isatty() and console.vt_ready() and not args.no_color)
    )

    config = dumper.load_config(CONFIG_PATH)
    if args.game_dir:
        config["game_dir"] = args.game_dir
    if args.out:
        config["dump_dir"] = args.out

    if args.selftest:
        return selftest.run()

    if args.preview:
        console.set_enabled(False)
        state = tui.probe(config)
        print(tui.render_screen(state))
        print("\n  select [1-2] > ")
        return 0

    if args.dump:
        state = dumper.detect(config)
        if state.install is None:
            print("error: ROB RUN install not found", file=sys.stderr)
            print(
                "hint: pass --game-dir or set game_dir in config.json",
                file=sys.stderr,
            )
            return 2
        try:
            result = dumper.dump(
                config,
                state.install,
                progress=lambda text: print(f"[*] {text}", flush=True),
                out_dir=config.get("dump_dir") or None,
            )
        except dumper.DumpError as exc:
            print(f"error: {exc}", file=sys.stderr)
            if exc.hint:
                print(f"hint: {exc.hint}", file=sys.stderr)
            return 1
        print(f"[ok] dump written to {result.folder}")
        for file in result.files:
            print(f"     {file.name}")
        return 0

    tui.run(config, CONFIG_PATH)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
