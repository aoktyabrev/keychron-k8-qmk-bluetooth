#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Verify package files without opening hardware or changing files."""
import hashlib
from pathlib import Path, PurePosixPath


def verify(root):
    root = Path(root).resolve()
    seen = set()
    for line in (root / 'SHA256SUMS').read_text(encoding='utf-8').splitlines():
        digest, name = line.split('  ', 1)
        relative = PurePosixPath(name)
        if (len(digest) != 64 or any(c not in '0123456789abcdef' for c in digest)
                or relative.is_absolute() or '..' in relative.parts or '\\' in name
                or name in seen or not relative.parts):
            raise ValueError('Invalid or duplicate checksum entry: ' + name)
        seen.add(name)
        path = root.joinpath(*relative.parts)
        if not path.resolve().is_relative_to(root):
            raise ValueError('Path escapes package: ' + name)
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError('Missing or changed package file: ' + name)
    if not seen:
        raise ValueError('Empty checksum manifest')
    return len(seen)


if __name__ == '__main__':
    try:
        count = verify(Path(__file__).parent)
    except (OSError, ValueError) as error:
        raise SystemExit('FAIL: ' + str(error))
    print('OK: SHA256 verified for', count, 'package files. No hardware access.')
