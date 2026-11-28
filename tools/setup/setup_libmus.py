#!/usr/bin/env python3
"""Install the source of libmus into lib/libmus/src/ (gitignored).

    tools/setup/setup_libmus.py          download it from n64sdkmod
    tools/setup/setup_libmus.py DIR      take it from DIR instead: an n64sdkmod checkout, or the
                                         `lib` folder of libmus 3.14

libmus (Software Creations; some headers are Silicon Graphics') is proprietary, so this repository
does not include it.
https://github.com/ModernN64SDKArchives/n64sdkmod has the source with a few changes, which are
undone here: every file must then have the sha256 of libmus 3.14's (line endings ignored). Last
come the changes of Hercules' older revision (lib/libmus/README.md).
"""
from __future__ import annotations

import hashlib
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
COMMIT = "d27d200a34b5b4f6dcde092153fdc67157b8a8ae"
URL = f"https://raw.githubusercontent.com/ModernN64SDKArchives/n64sdkmod/{COMMIT}/"

LIBS = {  # sdkmod, sdk: its folder in n64sdkmod and in 3.14; files: first 16 digits of the 3.14 sha256
    "libmus": dict(sdkmod="packages/libmus/usr/src/PR/libsrc/libmus", sdk="lib-src",
                   include=("libmus.h", "libmus_data.h"), files={
        "aud_dma.c":          "847a4e7fc728a349",
        "aud_dma.h":          "87c309489a18392f",
        "aud_samples.c":      "67dceb08e30b8bec",
        "aud_samples.h":      "3cad06829ee17a92",
        "aud_sched.c":        "a8e735a8da378c47",
        "aud_sched.h":        "295ec7951b949b4b",
        "aud_thread.c":       "580e87a078345f50",
        "aud_thread.h":       "87cac2e68c8a9720",
        "lib_memory.c":       "f7765e011d3c2416",
        "lib_memory.h":       "68d4511cc6a5fc2e",
        "libmus.h":           "2f33d2f7bb2a24f8",
        "libmus_config.h":    "5c028293bec62c37",
        "libmus_data.h":      "3be46f7bfb00800e",
        "n_abi.h":            "13fa573f735812f4",
        "n_libaudio_sc.h":    "fb52827eea1e056c",
        "n_libaudio_sn_sc.h": "507afabcb13b508d",
        "n_synthInternals.h": "a936916220ecbfa7",
        "player.c":           "62ae0870211716a9",
        "player.h":           "c8c510621626a863",
        "player_api.c":       "ff6cc150374b1b0d",
        "player_commands.c":  "d9d694d288749ecc",
        "player_fifo.c":      "ce2fed05be39a40d",
        "player_fifo.h":      "fd4208f184e374b6",
        "player_fx.c":        "293d42fc3e565702",
        "player_fx.h":        "64e37bd1bc451e3f",
        "synthInternals.h":   "231aa55af4108633",
    }),
}


def digest(text: bytes) -> str:
    return hashlib.sha256(text).hexdigest()[:16]


def sdkmod_path(lib: dict, name: str) -> str:
    """Where n64sdkmod keeps the file: the .c files others #include are .inc.c in a subfolder."""
    if name in lib["include"]:
        return f"{lib['sdkmod']}/include/{name}"
    if re.fullmatch(r"player_(api|commands|fifo)\.c", name):
        return f"{lib['sdkmod']}/src/playerinc/{name[:-2]}.inc.c"
    if re.fullmatch(r"n_\w+_add\d+\.c", name):
        return f"{lib['sdkmod']}/src/inc/{name[:-2]}.inc.c"
    return f"{lib['sdkmod']}/src/{name}"


def undo_sdkmod(name: str, text: bytes) -> bytes:
    """n64sdkmod's text -> 3.14's."""
    text = re.sub(rb'#include "(?:playerinc|inc)/(\w+)\.inc\.c"', rb'#include "\1.c"', text)
    if name == "player.c":  # "3.141": a release-mode option, a comment and an envelope fix
        text = text.replace(b"Version 3.141", b"Version 3.14")
        text = re.sub(rb"#ifdef _FX_FULL_RELEASE_MODE\n.*?#endif\n", b"", text, flags=re.S)
        text = text.replace(b"cp->env_count--; */", b"cp->env_count--; *.")
        text = text.replace(b">>8)*cp->env_speed_calc)>>10) - cp->env_attack_speed;",
                            b">>8) - cp->env_attack_speed)*cp->env_speed_calc)>>10;")
    elif name == "aud_samples.c":
        text = re.sub(rb"#ifdef SUPPORT_NAUDIO\n(static u32 frame_samples_max;\n)#endif\n", rb"\1", text)
    elif name == "aud_thread.c":
        text = re.sub(rb"(#define EXTRA_SAMPLES_N +)20", rb"\g<1>15", text)
    return text


def game_edits(name: str, text: bytes) -> bytes:
    """3.14's text -> the revision the game has."""
    if name == "player.c":
        # 98.12.15 undone: velocities go straight into the channel, a rest's too
        a = text.index(b"/* modified 98.12.15")
        a, b = text.index(b"u8 vel", a), text.index(b"if(note != REST)", a)
        block = re.sub(rb"\bvel\b", b"cp->velocity", text[a:b].replace(b"u8 vel", b"vel", 1)).rstrip()
        text = text[:a] + block + text[text.index(b";", b) + 1:]
        # 99.01.29 undone: the env_count countdown is back
        text = re.sub(rb"/\* (cp->env_count--;) \*\.\n( *)/\* (if\(!cp->env_count\)) \*/", rb"\1\n\2\3", text)
    elif name == "aud_dma.c":  # 99.01.12 (v3.13) undone: a buffer hit leaves keep_count alone
        text = re.sub(rb"\n[^\n]*modification 99\.01\.12[^\n]*\n[^\n]*keep_count[^\n]*", b"", text)
    return text


def download(dst: Path) -> None:
    config = "".join(f'url = "{URL}{path}"\noutput = "{dst}/{path}"\n'
                     for lib in LIBS.values() for path in (sdkmod_path(lib, n) for n in lib["files"]))
    r = subprocess.run(["curl", "-fsSL", "--create-dirs", "--retry", "3", "--max-time", "60",
                        "--parallel", "-K", "-"], input=config, text=True)
    if r.returncode:
        sys.exit(f"error: the download from {URL} failed; see --help for using a local copy")


def install(src: Path) -> None:
    out = {}
    for key, lib in LIBS.items():
        sdk = (src / lib["sdk"]).is_dir()
        for name, want in lib["files"].items():
            path = src / (f"{lib['sdk']}/{name}" if sdk else sdkmod_path(lib, name))
            if not path.is_file():
                sys.exit(f"error: {path} is missing")
            text = path.read_bytes().replace(b"\r\n", b"\n")
            if digest(text) != want:
                text = undo_sdkmod(name, text)
            if digest(text) != want:
                sys.exit(f"error: {path} is not the file of libmus 3.14 or n64sdkmod")
            out[ROOT / f"lib/{key}/src" / name] = game_edits(name, text)
    for path, text in out.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text)
    print(f"installed {len(out)} files in {', '.join(f'lib/{k}/src' for k in LIBS)}")


def main() -> int:
    if len(sys.argv) > 2 or sys.argv[1:2] in (["-h"], ["--help"]):
        sys.exit(__doc__)
    if len(sys.argv) == 2:
        install(Path(sys.argv[1]))
        return 0
    with tempfile.TemporaryDirectory() as tmp:
        download(Path(tmp))
        install(Path(tmp))
    return 0


if __name__ == "__main__":
    sys.exit(main())
