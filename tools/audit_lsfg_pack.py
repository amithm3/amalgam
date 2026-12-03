#!/usr/bin/env python3
"""Offline bounds and ABI audit for a locally generated LSFG pack."""
from __future__ import annotations

import hashlib
from pathlib import Path
import struct
import sys

HEAD = '<8sII6I7Q6iQ4I8i6i'
PASS = '<4B2H16s16h6I'


def audit(path: Path) -> None:
    data = path.read_bytes()
    h = struct.unpack_from(HEAD, data)
    nk, ni, np, nh, nc, ncode = h[3:9]
    off_tables, off_mark, off_const, off_stream, off_ui, off_images, total = h[9:16]
    fw, fh, null, nvar, table_sz, pct = h[16:22]
    assert h[0] == b'LPZPACK1' and h[1] == 2 and h[2] == 0
    assert (fw, fh, nvar, pct) == (1920, 1080, 3, 50)
    assert not h[-2] and not h[25]  # no external game vectors / quality mode
    assert 0 <= null < ni and 0 < nk <= 256 and 0 < np <= 4096
    assert off_tables >= ncode
    assert off_tables + 6 * np * table_sz <= off_mark
    assert off_mark + 0x1000 <= off_const
    assert off_const + nc <= off_stream
    assert off_stream + 8 * 0x8000 <= off_ui
    assert off_images < total <= 160 << 20
    pos = struct.calcsize(HEAD)
    kernels = [struct.unpack_from('<9I', data, pos + i * 36) for i in range(nk)]
    pos += nk * 36
    images = [struct.unpack_from('<6I', data, pos + i * 24) for i in range(ni)]
    pos += ni * 24
    passes = [struct.unpack_from(PASS, data, pos + i * 80) for i in range(np)]
    pos += np * 80
    hipatch = [struct.unpack_from('<I', data, pos + i * 4)[0] for i in range(nh)]
    pos += nh * 4
    assert pos + nc + ncode == len(data)
    assert sum(k[8] != 0 for k in kernels) == 25
    assert all(k[0] < ncode for k in kernels)
    assert all(p < ncode // 4 for p in hipatch)
    assert all(im[0] + im[1] <= total - off_images for im in images)
    max_table = 0
    for i, p in enumerate(passes):
        assert p[0] < nk and p[2] <= 16, i
        used = 0
        for j in range(p[2]):
            ty, ref = chr(p[6][j]), p[7 + j]
            assert ty in 'UBPTI', (i, j)
            if ref >= 0:
                assert ref < ni, (i, j, ref)
            elif ty == 'U':
                assert -100 - nc // 48 < ref <= -100, (i, j, ref)
            elif ty in 'TI':
                assert ref in (-1, -2, -3), (i, j, ref)
            elif ty == 'B':
                assert ref == -11, (i, j, ref)
            if kernels[p[0]][8]:
                used += {'U': 16, 'B': 16, 'P': 48, 'T': 48, 'I': 32}[ty]
        max_table = max(max_table, used)
        assert used <= table_sz, (i, used, table_sz)
    print(f'PASS: {path} ({len(data):,} bytes, SHA256 {hashlib.sha256(data).hexdigest()})')
    print(f'{nk} kernels ({sum(k[8] != 0 for k in kernels)} PSBC), {np} passes, '
          f'{ni} images, {total >> 20} MiB GPU allocation, largest PSBC table {max_table}/{table_sz}')


if __name__ == '__main__':
    audit(Path(sys.argv[1] if len(sys.argv) > 1 else 'private/lossless.pack'))
