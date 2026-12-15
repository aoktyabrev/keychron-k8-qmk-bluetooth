#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Real candidate C against RAM registers; never connects to a device."""
from pathlib import Path
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[2]
KEY = ROOT / 'keyboards/keychron/k8/keymaps/custom'
with tempfile.TemporaryDirectory(prefix='k8-pg-') as tmp:
    output = str(Path(tmp) / 'pg')
    subprocess.run(['gcc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-fno-pie', '-no-pie',
                    '-I'+str(KEY), '-I'+str(ROOT/'quantum'), str(Path(__file__).with_name('test_stock_pg.c')),
                    *[str(KEY/(name+'.c')) for name in ('stock_pg', 'profile_sealed', 'profile_v2', 'profile_storage', 'flash_qualification')],
                    '-o', output], check=True)
    subprocess.run([output], check=True)
