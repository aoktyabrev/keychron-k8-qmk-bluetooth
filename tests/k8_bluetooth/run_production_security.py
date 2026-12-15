#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright 2026 Artem Oktyabrev
"""Targeted debug-disabled linkage and existing Feature wire regression, no hardware."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
BT = ROOT / 'keyboards/keychron/k8/bluetooth'


def main():
    common = ['gcc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
              '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-fno-pie', '-no-pie']
    for path in ('tests/k8_bluetooth/stubs',
                 'keyboards/keychron/k8/bluetooth', 'keyboards/keychron/k8/keymaps/custom'):
        common += ['-I' + str(ROOT / path)]
    variants = [[], ['K8_BT_DIAGNOSTICS_V2'], ['K8_BT_RX_CAPTURE'],
                ['K8_BT_DIAGNOSTICS_V2', 'K8_BT_RX_CAPTURE', 'K8_STATUS_POWER']]
    with tempfile.TemporaryDirectory(prefix='k8-security-') as tmp:
        for index, defines in enumerate(variants):
            target = str(Path(tmp) / ('disabled-' + str(index)))
            subprocess.run(common + ['-D' + d for d in defines] +
                           [str(ROOT / 'tests/k8_bluetooth/test_debug_disabled.c'),
                            str(BT / 'bt_debug.c'), '-o', target], check=True)
            subprocess.run([target], check=True)
        defines = ['K8_BT_DIAGNOSTICS_V2', 'K8_BT_RX_CAPTURE', 'K8_STATUS_POWER',
                   'K8_BLUETOOTH_DEBUG', 'K8_BT_HOST_TEST', 'K8_BT_FUNCTIONAL',
                   'K8_BLUETOOTH_STAGE=5', 'K8_BT_BOOT_RGB=2', 'OSAL_ST_FREQUENCY=187500']
        target = str(Path(tmp) / 'diagnostic-wire')
        subprocess.run(common + ['-D' + d for d in defines] +
                       [str(ROOT / 'tests/k8_bluetooth/test_capture_wire.c'),
                        str(BT / 'bt_debug.c'), str(BT / 'bt_rx_capture.c'), '-o', target], check=True)
        subprocess.run([target], check=True)
    print('PASS: four disabled variants and existing diagnostic wire test (ASan/UBSan).')


if __name__ == '__main__':
    main()
