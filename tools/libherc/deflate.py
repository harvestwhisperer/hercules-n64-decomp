"""zlib streams as zlib 1.0.8 writes them, through the host tool built from tools/deflate108/.

The resource archive was compressed with zlib 1.0.8 at the default level (6). Modern zlib gives
the same stream for most entries, but 1.0.8 also ends a block early when the block so far looks
compressible (`_tr_tally` in trees.c), which later versions compile out; about 2.5% of the
entries depend on it.
"""
from __future__ import annotations

import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = Path(os.environ.get("DEFLATE108", ROOT / "build/tools/deflate108"))
LEVEL = 6


def compress_many(blobs: list[bytes], level: int = LEVEL) -> list[bytes]:
    """zlib streams of `blobs`, in one run of the tool."""
    if not blobs:
        return []
    if not TOOL.exists():
        raise SystemExit(f"{TOOL} is missing: build it with `make {TOOL.relative_to(ROOT)}`")
    with tempfile.TemporaryDirectory() as tmp:
        args = []
        for k, b in enumerate(blobs):
            src = Path(tmp) / f"{k}"
            src.write_bytes(b)
            args += [str(src), f"{src}.z"]
        subprocess.run([str(TOOL), str(level), *args], check=True)
        return [(Path(tmp) / f"{k}.z").read_bytes() for k in range(len(blobs))]


def compress(blob: bytes, level: int = LEVEL) -> bytes:
    return compress_many([blob], level)[0]
