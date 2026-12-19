#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright 2026 Artem Oktyabrev
"""Focused adapter recovery tests with real codec/state/transport and hardware mocks."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
BT = ROOT / 'keyboards/keychron/k8/bluetooth'
TEST = ROOT / 'tests/k8_bluetooth'
CASES = ('startup', 'normal', 'fault', 'timeout', 'persistent', 'unavailable', 'disconnected',
         'reset', 'wrap', 'slot', 'slot_fault', 'os_fault', 'cable', 'radio_barriers')


def compile_fixture(source, target):
    command = ['gcc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
               '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-fno-pie', '-no-pie',
               '-DK8_BT_HOST_TEST', '-DK8_BT_FUNCTIONAL', '-DK8_BT_DIAGNOSTICS_V2',
               '-DK8_BLUETOOTH_STAGE=5', '-I' + str(TEST / 'stubs'), '-I' + str(source)]
    command += [str(TEST / 'test_reliability.c')]
    command += [str(source / f) for f in ('bluetooth.c', 'bt_transport.c', 'bt_protocol.c',
                                         'bt_state.c', 'bt_metrics.c', 'bt_debug.c')]
    subprocess.run(command + ['-o', str(target)], check=True)


def existing_regressions(directory):
    flags = ['gcc', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
             '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-fno-pie', '-no-pie',
             '-I' + str(BT)]
    binary = directory / 'core'
    subprocess.run(flags + [str(TEST / 'test_core.c')] +
                   [str(BT / f) for f in ('bt_protocol.c', 'bt_transport.c', 'bt_state.c')] +
                   ['-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
    binary = directory / 'functional-integration'
    extra = ['-Wno-unused-function', '-DK8_BT_FUNCTIONAL', '-DK8_BLUETOOTH_STAGE=5',
             '-DK8_BT_HOST_TEST', '-DFUNCTIONAL_INTEGRATION', '-DK8_BT_RX_CAPTURE',
             '-DK8_FACTORY_KEYS', '-I' + str(ROOT / 'tests/k8_factory/stubs'),
             '-I' + str(TEST / 'stubs'), '-I' + str(ROOT / 'quantum'),
             '-I' + str(ROOT / 'keyboards/keychron/k8/keymaps/custom')]
    subprocess.run(flags + extra + [str(TEST / 'test_functional.c')] +
                   [str(BT / f) for f in ('bluetooth.c', 'bt_spi_sn32.c', 'bt_protocol.c',
                                         'bt_transport.c', 'bt_state.c')] +
                   ['-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', help='Optional local Git revision for expected-failure regressions')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='k8-reliability-') as tmp:
        directory = Path(tmp)
        binary = directory / 'candidate'
        compile_fixture(BT, binary)
        for name in CASES:
            subprocess.run([str(binary), name], check=True)
        existing_regressions(directory)
        if args.baseline:
            legacy = directory / 'baseline'
            shutil.copytree(BT, legacy)
            for name in ('bluetooth.c', 'bt_transport.c', 'bt_transport.h'):
                data = subprocess.check_output(['git', 'show', args.baseline +
                                                ':keyboards/keychron/k8/bluetooth/' + name], cwd=ROOT)
                (legacy / name).write_bytes(data)
            old_binary = directory / 'old'
            compile_fixture(legacy, old_binary)
            for name in ('fault', 'timeout', 'disconnected', 'reset'):
                result = subprocess.run([str(old_binary), name], capture_output=True, text=True)
                if result.returncode == 0 or 'Assertion' not in result.stderr:
                    raise AssertionError('Baseline did not fail the expected assertion: ' + name)
                print('Expected baseline FAIL:', name)
    print('All targeted recovery tests passed under ASan/UBSan. No hardware access.')


if __name__ == '__main__':
    main()
