#!/usr/bin/env python3
"""Compare a built ROM to the original; on mismatch, report the first differing ranges.

Usage: verify_rom.py <built.z64> <original.z64> [--max 10]
"""
import hashlib
import sys


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    limit = 10
    if "--max" in sys.argv:
        limit = int(sys.argv[sys.argv.index("--max") + 1])
    built, orig = (open(p, "rb").read() for p in args[:2])
    hb, ho = hashlib.sha1(built).hexdigest(), hashlib.sha1(orig).hexdigest()
    if hb == ho:
        print(f"OK  {args[0]} matches {args[1]} (sha1 {hb})")
        return 0
    print(f"MISMATCH  {args[0]} sha1 {hb}  vs  {args[1]} sha1 {ho}")
    if len(built) != len(orig):
        print(f"  size 0x{len(built):X} vs 0x{len(orig):X}")
    n = min(len(built), len(orig))
    i, shown = 0, 0
    while i < n and shown < limit:
        if built[i] != orig[i]:
            j = i
            while j < n and built[j] != orig[j]:
                j += 1
            print(f"  diff 0x{i:07X}-0x{j:07X} ({j - i} bytes)")
            shown += 1
            i = j
        else:
            i += 1
    return 1


if __name__ == "__main__":
    sys.exit(main())
