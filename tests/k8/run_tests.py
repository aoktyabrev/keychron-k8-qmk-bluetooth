#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright 2026 Artem Oktyabrev
"""Run every K8 host regression: firmware C modules under ASan/UBSan and the
Python scheme tool. No USB device is opened and no hardware is accessed.

Usage: python3 tests/k8/run_tests.py [-k NAME] [--list]
"""
import argparse
import importlib.util
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BT = ROOT / 'keyboards/keychron/k8/bluetooth'
KEY = ROOT / 'keyboards/keychron/k8/keymaps/custom'
TB = ROOT / 'tests/k8_bluetooth'
TC = ROOT / 'tests/k8_custom'
TS = ROOT / 'tests/k8_storage'
CC = os.environ.get('CC', 'gcc')
FLAGS = ['-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
         '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
         '-fno-omit-frame-pointer', '-fno-pie', '-no-pie']
RELIABILITY_CASES = ('startup', 'normal', 'fault', 'timeout', 'persistent', 'unavailable',
                     'disconnected', 'reset', 'wrap', 'slot', 'slot_fault', 'os_fault',
                     'cable', 'radio_barriers')


def bt(*names):
    return [BT / (n + '.c') for n in names]


def key(*names):
    return [KEY / (n + '.c') for n in names]


STORAGE = ('profile_journal', 'profile_sealed', 'profile_v2', 'profile_storage', 'stock_pg')
SESSION_INCLUDES = [TS / 'session_stubs', KEY, BT, ROOT / 'quantum']

# name: (test source, module sources, include dirs, defines, argument sets)
C_TESTS = {
    'bt-core': (TB / 'test_core.c', bt('bt_protocol', 'bt_transport', 'bt_state'), [BT], [], [()]),
    'bt-reliability': (TB / 'test_reliability.c',
                       bt('bluetooth', 'bt_transport', 'bt_protocol', 'bt_state', 'bt_metrics', 'bt_debug'),
                       [TB / 'stubs', BT], ['K8_BT_HOST_TEST'], [(c,) for c in RELIABILITY_CASES]),
    'bt-functional': (TB / 'test_functional.c',
                      bt('bluetooth', 'bt_spi_sn32', 'bt_protocol', 'bt_transport', 'bt_state'),
                      [TB / 'stubs', ROOT / 'quantum', KEY, BT],
                      ['K8_BT_HOST_TEST', 'FUNCTIONAL_INTEGRATION'], [()]),
    'bt-spi': (TB / 'test_spi.c', bt('bt_spi_sn32', 'bt_protocol'), [TB / 'stubs', BT],
               ['K8_BT_HOST_TEST'], [()]),
    'bt-integration': (TB / 'test_integration.c',
                       bt('bluetooth', 'bt_spi_sn32', 'bt_protocol', 'bt_transport', 'bt_state', 'bt_metrics'),
                       [TB / 'stubs', ROOT / 'quantum', KEY, BT], ['K8_BT_HOST_TEST'], [()]),
    'bt-rgb-coexist': (TB / 'test_rgb_coexist.c', bt('bt_spi_sn32', 'bt_protocol', 'bt_metrics'),
                       [TB / 'rgb_stubs', TB / 'stubs', BT], ['K8_BT_HOST_TEST'], [()]),
    'bt-metrics': (TB / 'test_metrics.c', bt('bt_metrics'), [TB / 'stubs', BT], ['K8_BT_HOST_TEST'], [()]),
    'bt-stack-probe': (TB / 'test_stack_probe.c', bt('bt_stack_probe'), [TB / 'stubs', BT],
                       ['K8_BT_HOST_TEST'], [()]),
    'bt-ram-eeprom': (TB / 'test_ram_eeprom.c', bt('bt_eeprom_ram'), [TB / 'stubs', BT, ROOT / 'quantum'],
                      ['EEPROM_CUSTOM'], [()]),
    'bt-boot-rgb': (TB / 'test_boot_rgb.c', bt('bt_rgb_boot'), [TB / 'rgb_stubs', BT], [], [()]),
    'bt-capture': (TB / 'test_capture.c', bt('bt_rx_capture', 'bt_transport', 'bt_protocol', 'bt_debug'),
                   [TB / 'stubs', BT], ['K8_BT_HOST_TEST'], [()]),
    'bt-debug-disabled': (TB / 'test_debug_disabled.c', bt('bt_debug'), [TB / 'stubs', BT, KEY], [], [()]),
    'bt-debug-wire': (TB / 'test_capture_wire.c', bt('bt_debug', 'bt_rx_capture'), [TB / 'stubs', BT, KEY],
                      ['K8_BLUETOOTH_DEBUG', 'K8_BT_HOST_TEST', 'OSAL_ST_FREQUENCY=187500'], [()]),
    'openrgb': (TC / 'test_openrgb.c', [ROOT / 'quantum/openrgb.c'],
                [TC / 'stubs', ROOT / 'quantum'], [], [()]),
    'profile-codec-v1': (TC / 'test_profile_storage.c', key('profile_storage'), [KEY, ROOT / 'quantum'], [], [()]),
    'profile-codec-v2': (TS / 'test_codec_v2.c', key('profile_v2', 'profile_storage'), [KEY, ROOT / 'quantum'],
                         [], [()]),
    'stock-pg': (TS / 'test_stock_pg.c', key('stock_pg', 'profile_sealed', 'profile_v2', 'profile_storage'),
                 [KEY, ROOT / 'quantum'], [], [()]),
    'profile-journal': (TS / 'test_profile_journal.c', key(*STORAGE), [KEY, ROOT / 'quantum'], [], [()]),
    'profile-session': (TS / 'test_profile_session.c', key('profile_session'), SESSION_INCLUDES, [], [()]),
    'profile-ui': (TS / 'test_rgb_profiles.c', key('rgb_profiles', *STORAGE), SESSION_INCLUDES, [], [()]),
}


def compile_c(name, source, modules, includes, defines, directory):
    target = directory / name
    command = [CC, *FLAGS, *['-I' + str(i) for i in includes], *['-D' + d for d in defines],
               str(source), *[str(m) for m in modules], '-o', str(target)]
    subprocess.run(command, check=True)
    return target


def office_save(directory):
    """Office scheme from the shipped JSON through the real profile UI/journal code."""
    sys.path.insert(0, str(ROOT / 'util'))
    from k8_rgb_schemes import configuration, plan
    colours, value = plan(configuration(), 'office')
    assert value == 115
    values = ','.join(str(v) for rgb in colours for v in rgb)
    source = (TS / 'test_rgb_profiles.c').read_text()
    injected = (TS / 'office_save_main.inc').read_text().replace('OFFICE_BYTES', values)
    assert source.count('int main(void){') == 1
    path = directory / 'office_save.c'
    path.write_text(source.replace('int main(void){', injected))
    binary = compile_c('office-save', path, key('rgb_profiles', *STORAGE), SESSION_INCLUDES, [], directory)
    subprocess.run([str(binary)], check=True)


def schemes():
    spec = importlib.util.spec_from_file_location('k8_rgb_schemes', ROOT / 'util/k8_rgb_schemes.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    data = module.configuration()
    assert len(data['layout']) == 87
    for name in data['schemes']:
        colours, brightness = module.plan(data, name)
        assert len(colours) == 87 and 0 <= brightness <= 255
        assert all(len(c) == 3 and all(0 <= v <= 255 for v in c) for c in colours)
    assert len(module.report(bytes((9, 1, 86, 0, 255, 255)))) == 65
    # The scheme tool and stored profiles address OpenRGB Direct by mode index.
    header = (KEY / 'profile_v2.h').read_text()
    assert f'PROFILE_V2_MODE_MAX={module.DIRECT_MODE}' in header.replace(' ', ''), \
        'util/k8_rgb_schemes.py DIRECT_MODE must equal PROFILE_V2_MODE_MAX'
    print('PASS schemes: JSON, plans, report framing and Direct mode index')


PY_TESTS = {'schemes': schemes, 'office-save': None}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('-k', action='append', default=[], help='run only tests whose name contains this text')
    parser.add_argument('--list', action='store_true', help='list test names')
    args = parser.parse_args()
    names = [*C_TESTS, *PY_TESTS]
    if args.list:
        print('\n'.join(names))
        return
    selected = [n for n in names if not args.k or any(k in n for k in args.k)]
    if not selected:
        parser.error('no test matches')
    with tempfile.TemporaryDirectory(prefix='k8-tests-') as tmp:
        directory = Path(tmp)
        for name in selected:
            if name in C_TESTS:
                source, modules, includes, defines, runs = C_TESTS[name]
                binary = compile_c(name, source, modules, includes, defines, directory)
                for run in runs:
                    subprocess.run([str(binary), *run], check=True, stdout=subprocess.DEVNULL)
                print(f'PASS {name} ({len(runs)} run{"s" if len(runs) > 1 else ""})')
            elif name == 'office-save':
                office_save(directory)
                print('PASS office-save')
            else:
                PY_TESTS[name]()
    print(f'All {len(selected)} K8 host test groups passed (ASan/UBSan, no hardware).')


if __name__ == '__main__':
    main()
