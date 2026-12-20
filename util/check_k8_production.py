#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright 2026 Artem Oktyabrev
"""Read-only K8 release ELF/BIN security, USB and layout validation. No hardware access.

Adapts the release ELF-symbol rejection approach used by goyamamoto/KeychronK8-QMK
release/build_all.sh (705ea31b5534d5284b0ca2a595edabbaa296a6a9).
This is an independent implementation for the pinned SN32 build and its USB ABI.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


# Public QMK USB ABI of the released firmware; no private baseline ELF required.
EXPECTED_USB = {
    'DeviceDescriptor': bytes.fromhex('120100020000004034340efe010001020001'),
    'ConfigurationDescriptor': bytes.fromhex('09025b00030100a0fa0904000001030101000921110100012240000705810308000a09040100020300000009211101000122220007058203400001070503034000010904020001030000000921110100012232000705840320000a'),
    'RawReport': bytes.fromhex('0660ff0961a1010962150026ff009540750881020963150026ff00954075089102c0'),
    'KeyboardReport': bytes.fromhex('05010906a101050719e029e7150025019508750181029501750881010507190029ff150026ff00950675088100050819012905950575019102950175039101c0'),
    'SharedReport': bytes.fromhex('05010980a101850319012ab700150126b700950175108100c0050c0901a101850419012aa002150126a002950175108100c0'),
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


class Elf:
    def __init__(self, path):
        self.raw = path.read_bytes()
        self.sections = {}
        lines = subprocess.check_output(['arm-none-eabi-objdump', '-h', str(path)], text=True).splitlines()
        for i, line in enumerate(lines):
            m = re.match(r'\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)', line)
            if m:
                name, *values = m.groups()
                self.sections[name] = dict(zip(('size', 'vma', 'lma', 'offset'), (int(v, 16) for v in values)), flags=lines[i+1])
        self.symbols = {}
        text = subprocess.check_output(['arm-none-eabi-nm', '-S', '--defined-only', str(path)], text=True)
        for line in text.splitlines():
            parts = line.split()
            if len(parts) in (3, 4):
                value, name = int(parts[0], 16), parts[-1]
                size = int(parts[1], 16) if len(parts) == 4 else 0
                self.symbols.setdefault(name, []).append((value, size))
        require(self.sections and self.symbols, 'Could not parse ELF')

    def value(self, name):
        values = self.symbols[name]
        require(len(values) == 1, 'Ambiguous symbol: ' + name)
        return values[0][0]

    def data(self, name):
        address, size = self.symbols[name][0]
        require(size > 0, 'No symbol size: ' + name)
        for section in self.sections.values():
            if 'CONTENTS' in section['flags'] and section['vma'] <= address and address + size <= section['vma'] + section['size']:
                start = section['offset'] + address - section['vma']
                return self.raw[start:start+size]
        raise ValueError('No file-backed symbol: ' + name)


def configuration(data, raw_length):
    normalized = bytearray(data)
    interface = None
    endpoints = []
    pos = 0
    while pos < len(data):
        length, kind = data[pos:pos+2]
        require(length >= 2 and pos + length <= len(data), 'Malformed USB descriptor')
        if kind == 4:
            interface = data[pos+2]
        if kind == 0x21 and interface == 1:
            require(int.from_bytes(data[pos+7:pos+9], 'little') == raw_length, 'RAW report length mismatch')
            normalized[pos+7:pos+9] = b'\0\0'  # Only RAW report length may change.
        if kind == 5:
            endpoints.append((data[pos+2], int.from_bytes(data[pos+4:pos+6], 'little')))
        pos += length
    require(pos == len(data), 'Descriptor length mismatch')
    return bytes(normalized), endpoints


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--elf', type=Path, required=True)
    parser.add_argument('--bin', type=Path, required=True)
    parser.add_argument('--baseline-elf', type=Path, help='Optional historical debug-enabled beta.1 ELF comparison')
    parser.add_argument('--diagnostic', action='store_true')
    args = parser.parse_args()
    elf = Elf(args.elf)
    baseline = Elf(args.baseline_elf) if args.baseline_elf else None
    sensitive = ('last_tx', 'k8_debug_get_buf', 'k8_debug_set_buf',
                 'k8_bt_debug_get_report', 'k8_bt_debug_task', 'k8_bt_debug_command',
                 'bt_metrics_scan', 'bt_capture_store', 'k8_feedback_diag', 'k8_feedback_test_idle')
    for name in sensitive:
        require((name in elf.symbols) == args.diagnostic, 'Unexpected diagnostic symbol presence: ' + name)
    # A one-byte SPI state named last_rx is legitimate; a saved frame is not.
    if not args.diagnostic:
        require(not any(size == 17 for _, size in elf.symbols.get('last_rx', [])), 'Saved RX frame in production')
        for name in ('snapshots', 'events'):
            require(name not in elf.symbols, 'Diagnostic buffer in production: ' + name)
    expected = {name: baseline.data(name) if baseline else data for name, data in EXPECTED_USB.items()}
    for name in ('DeviceDescriptor', 'KeyboardReport', 'SharedReport'):
        require(elf.data(name) == expected[name], name + ' changed')
    raw = elf.data('RawReport')
    feature = bytes.fromhex('096495207508b182')
    old = expected['RawReport']
    if baseline:
        require(old[-9:-1] == feature, 'Unexpected baseline Feature descriptor')
        production_raw = old[:-9] + old[-1:]
    else:
        production_raw = old
    expected_raw = production_raw[:-1] + feature + production_raw[-1:] if args.diagnostic else production_raw
    require(raw == expected_raw, 'RAW HID ABI changed')
    config, endpoints = configuration(elf.data('ConfigurationDescriptor'), len(raw))
    old_config, old_endpoints = configuration(expected['ConfigurationDescriptor'], len(old))
    require(config == old_config and endpoints == old_endpoints, 'USB configuration/endpoints changed')
    require((0x03, 64) in endpoints and (0x82, 64) in endpoints, 'OpenRGB endpoints missing')
    require(elf.data('DeviceDescriptor')[8:12] == bytes.fromhex('34340efe'), 'VID/PID changed')
    if not args.diagnostic:
        for name in ('console_task', 'ConsoleReport', 'iton_bt_log'):
            require(name not in elf.symbols, 'Debug console in production: ' + name)
    flash_end, ram = 0, []
    for name, section in elf.sections.items():
        size, vma, lma = (section[k] for k in ('size', 'vma', 'lma'))
        if not size or 'ALLOC' not in section['flags']:
            continue
        if vma >= 0x20000000:
            require(0x20000000 <= vma < vma + size <= 0x20002000, name + ' outside SRAM')
            ram.append((vma, vma + size))
        else:
            require(0 <= vma < vma + size <= 0x10000, name + ' outside Flash')
        if 'LOAD' in section['flags'] and name != '.flag':
            require(0 <= lma < lma + size <= 0xF000, name + ' overlaps reserved Flash')
            flash_end = max(flash_end, lma + size)
    ram.sort()
    require(all(a[1] <= b[0] for a, b in zip(ram, ram[1:])), 'SRAM section overlap')
    for name, value in {'__profiles_start__': 0xF000, '__profiles_end__': 0xFA00,
                        '__qmk_eeprom_start__': 0xFA00, '__qmk_eeprom_end__': 0xFFC0}.items():
        require(elf.value(name) == value, 'Flash guard changed: ' + name)
    for name in ('stock_pg_replace64', 'k8_profile_replace', 'profile_journal_reset',
                 'k8_usb_wakeup', 'bt_stack_probe_init', 'bt_stack_probe_step', 'bt_stack_probe_unused'):
        require(name in elf.symbols, 'Safety/runtime function missing: ' + name)
    # Build stages that were removed before 1.0 must never come back silently.
    for pattern in (r'^bt_query', r'^bt_rgb_load', r'^bt_c1_', r'^c1_trace', r'^flash_probe',
                    r'^flash_qual', r'^k8_flash_probe', r'^__k8_forbid_flash_writes$',
                    r'^__k8_qualified_pg_profiles$'):
        found = [n for n in elf.symbols if re.search(pattern, n)]
        require(not found, 'Removed experimental code linked: ' + ', '.join(found))
    for name in ('FLASH_EraseSector', 'FLASH_ProgramPage', 'FLASH_ProgramDWord', 'EEPROM_Erase'):
        require(name not in elf.symbols, 'Unqualified Flash function: ' + name)
    for name in ('.profile_payload', '.eeprom_payload', '.service_payload'):
        require(elf.sections.get(name, {'size': 0})['size'] == 0, 'Unexpected reserved payload')
    require(elf.sections['.mstack']['size'] == 1024 and elf.sections['.pstack']['size'] == 2048, 'Stack allocations changed')
    # Unused SRAM after .bss (the .heap section; nothing allocates from it).
    # Production keeps >= 640 B; the diagnostic build carries capture buffers.
    require(elf.sections['.heap']['size'] >= (192 if args.diagnostic else 640), 'SRAM reserve below budget')
    image = args.bin.read_bytes()
    flag = elf.sections['.flag']
    require((flag['vma'], flag['lma'], flag['size']) == (0xFFFC, 0xFFFC, 4), 'Flag moved')
    require(len(image) == 65536 and image[-4:] == bytes.fromhex('5555aaaa'), 'BIN size/flag changed')
    # Match all ELF loadable payloads, not only the padding/flag.
    for section in elf.sections.values():
        if section['size'] and 'LOAD' in section['flags'] and 'CONTENTS' in section['flags']:
            n, start, offset = section['size'], section['lma'], section['offset']
            require(image[start:start+n] == elf.raw[offset:offset+n], 'BIN/ELF payload mismatch')
    result = dict(status='PASS', diagnostic=args.diagnostic,
                  sha256=hashlib.sha256(image).hexdigest(), bin_bytes=len(image),
                  application_lma_end=flash_end, flash_headroom=0xF000-flash_end,
                  data=elf.sections['.data']['size'], bss=elf.sections['.bss']['size'],
                  msp=1024, psp=2048, residual_sram=elf.sections['.heap']['size'],
                  raw_report_bytes=len(raw), feature_present=args.diagnostic, endpoints=endpoints)
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
