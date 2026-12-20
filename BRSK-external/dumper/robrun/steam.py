# ==========================================================================
#  Made by "broskie38." on unknowncheats !!
# ==========================================================================

"""Steam install discovery for ROB RUN (app 4262460)."""

from __future__ import annotations

import re
from dataclasses import dataclass, field
from pathlib import Path

try:
    import winreg
except ImportError:  # pragma: no cover - Windows only tool
    winreg = None

DEFAULT_APP_ID = "4262460"
GAME_FOLDER = "ROB RUN"
EXE_NAMES = ("rob run.exe", "robrun.exe", "rob-run.exe")


@dataclass(slots=True)
class Install:
    install_dir: str
    exe: str = ""
    gameassembly: str = ""
    unityplayer: str = ""
    metadata: str = ""
    data_dir: str = ""
    app_id: str = ""
    build_id: str = ""
    name: str = ""
    source: str = ""
    notes: list[str] = field(default_factory=list)

    @property
    def exe_name(self) -> str:
        return Path(self.exe).name if self.exe else ""


def _registry_value(root: int, subkey: str, value_name: str) -> str:
    if winreg is None:
        return ""
    try:
        with winreg.OpenKey(root, subkey) as key:
            value = winreg.QueryValueEx(key, value_name)[0]
            return str(value).strip().strip('"')
    except OSError:
        return ""


def steam_install_roots() -> list[Path]:
    roots: list[str] = []
    if winreg is not None:
        for root, subkey in (
            (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam"),
            (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam"),
            (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam"),
        ):
            for value_name in ("SteamPath", "InstallPath"):
                value = _registry_value(root, subkey, value_name)
                if value:
                    roots.append(value)
                    break
    for fallback in (
        r"C:\Program Files (x86)\Steam",
        r"C:\Program Files\Steam",
    ):
        roots.append(fallback)

    unique: list[Path] = []
    seen: set[str] = set()
    for value in roots:
        path = Path(value)
        key = str(path).lower()
        if key in seen:
            continue
        seen.add(key)
        unique.append(path)
    return unique


def parse_library_folders(text: str) -> list[str]:
    """Extract every quoted "path" value from a libraryfolders.vdf file."""
    matches = re.findall(r'"path"\s+"((?:[^"\\]|\\.)*)"', text)
    return [value.replace("\\\\", "\\") for value in matches]


def _read_text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def library_folders() -> list[Path]:
    libraries: list[Path] = []
    seen: set[str] = set()
    for steam_root in steam_install_roots():
        candidates = [steam_root]
        candidates.extend(
            Path(value)
            for value in parse_library_folders(
                _read_text(steam_root / "steamapps" / "libraryfolders.vdf")
            )
        )
        candidates.extend(
            Path(value)
            for value in parse_library_folders(
                _read_text(steam_root / "config" / "libraryfolders.vdf")
            )
        )
        for library in candidates:
            key = str(library).lower()
            if key in seen or not library.is_dir():
                continue
            seen.add(key)
            libraries.append(library)
    return libraries


def _read_manifest(library: Path, app_id: str) -> dict[str, str]:
    manifest = library / "steamapps" / f"appmanifest_{app_id}.acf"
    text = _read_text(manifest)
    if not text:
        return {}
    pairs: dict[str, str] = {}
    for key, value in re.findall(r'"([^"]+)"\s+"([^"]*)"', text):
        pairs.setdefault(key, value)
    return pairs


def build_install(
    folder: str | Path,
    app_id: str = DEFAULT_APP_ID,
    build_id: str = "",
    name: str = "",
    source: str = "folder",
) -> Install | None:
    """Inspect one folder and return install facts if it looks like the game."""
    try:
        root = Path(folder).expanduser()
    except (TypeError, ValueError, OSError):
        return None
    if not root.is_dir():
        return None
    if root.name.lower().endswith("_data"):
        root = root.parent

    exes = [
        path
        for path in root.glob("*.exe")
        if not path.name.lower().startswith("unitycrashhandler")
    ]
    exe = next((path for path in exes if path.name.lower() in EXE_NAMES), None)
    if exe is None and exes:
        exe = exes[0]
    if exe is None:
        return None

    data_dir: Path | None = None
    candidates = [root / f"{exe.stem}_Data"]
    candidates.extend(sorted(path for path in root.glob("*_Data") if path.is_dir()))
    for candidate in candidates:
        metadata_candidate = candidate / "il2cpp_data" / "Metadata" / "global-metadata.dat"
        if metadata_candidate.is_file() or (candidate / "globalgamemanagers").is_file():
            data_dir = candidate
            break

    metadata = ""
    if data_dir is not None:
        candidate = data_dir / "il2cpp_data" / "Metadata" / "global-metadata.dat"
        if candidate.is_file():
            metadata = str(candidate)

    gameassembly = root / "GameAssembly.dll"
    if not (gameassembly.is_file() or metadata):
        return None
    unityplayer = root / "UnityPlayer.dll"
    install = Install(
        install_dir=str(root),
        exe=str(exe),
        gameassembly=str(gameassembly) if gameassembly.is_file() else "",
        unityplayer=str(unityplayer) if unityplayer.is_file() else "",
        metadata=metadata,
        data_dir=str(data_dir) if data_dir is not None else "",
        app_id=str(app_id),
        build_id=str(build_id or ""),
        name=name or "ROB RUN",
        source=source,
    )
    if not install.gameassembly:
        install.notes.append("GameAssembly.dll not found")
    if not install.metadata:
        install.notes.append("global-metadata.dat not found")
    return install


def locate_install(config: dict, running_path: str = "") -> Install | None:
    """Config folder, then the running exe, then every Steam library."""
    app_id = str(config.get("app_id") or DEFAULT_APP_ID)

    override = str(config.get("game_dir") or "").strip()
    if override:
        # An explicit folder is authoritative: never dump a different build.
        return build_install(override, app_id=app_id, source="config.json")

    if running_path:
        install = build_install(
            Path(running_path).parent, app_id=app_id, source="running process"
        )
        if install is not None:
            return install

    for library in library_folders():
        manifest = _read_manifest(library, app_id)
        install_dir = manifest.get("installdir", "")
        if install_dir:
            install = build_install(
                library / "steamapps" / "common" / install_dir,
                app_id=app_id,
                build_id=manifest.get("buildid", ""),
                name=manifest.get("name", ""),
                source="steam library",
            )
            if install is not None:
                manifest_path = library / "steamapps" / f"appmanifest_{app_id}.acf"
                install.notes.append(f"manifest: {manifest_path}")
                return install
        install = build_install(
            library / "steamapps" / "common" / GAME_FOLDER,
            app_id=app_id,
            source="steam library (folder scan)",
        )
        if install is not None:
            return install
    return None
