#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright 2026 Artem Oktyabrev
"""Build and validate the single supported K8 production target; never flash or publish.

Adapted pattern: goyamamoto/KeychronK8-QMK release/build_all.sh and k8-ci.yml
at 705ea31b5534d5284b0ca2a595edabbaa296a6a9. No upstream driver code is copied.
"""
import argparse
from datetime import datetime, timezone
import hashlib
import importlib.metadata
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TARGET = 'keychron_k8_rgb_ansi_custom'
# The custom keymap's rules.mk defines the whole production configuration;
# only the diagnostic build adds K8_BLUETOOTH_DEBUG=yes.
FLAGS = []
DEPENDENCIES = ('lib/chibios', 'lib/chibios-contrib', 'lib/printf', 'lib/lufa')
OVERRIDES = ('MAKEFLAGS', 'MAKEOVERRIDES', 'CFLAGS', 'CXXFLAGS', 'CPPFLAGS',
             'ASFLAGS', 'LDFLAGS', 'EXTRAFLAGS', 'OPT_DEFS', 'MCUFLAGS')


def output(*command, **kwargs):
    return subprocess.check_output(command, cwd=ROOT, text=True, **kwargs).strip()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def preflight():
    require(sys.version_info[:2] == (3, 12), 'Use Python 3.12 and activate the build virtual environment.')
    for name in OVERRIDES:
        require(not os.environ.get(name), 'Unset ' + name + ': production flags must not be overridden.')
    for tool in ('git', 'make', 'qmk', 'arm-none-eabi-gcc', 'arm-none-eabi-ld',
                 'arm-none-eabi-nm', 'arm-none-eabi-objdump', 'arm-none-eabi-objcopy', 'arm-none-eabi-size'):
        require(shutil.which(tool), 'Missing ' + tool + '; see docs/BUILD.md.')
    require(Path(shutil.which('qmk')).parent.resolve() == Path(sys.executable).parent.resolve(),
            'qmk and Python must use the same environment; activate .venv.')
    for line in (ROOT / 'requirements-sonix.lock').read_text().splitlines():
        if not line or line.startswith('#'):
            continue
        name, wanted = line.split('==')
        try:
            actual = importlib.metadata.version(name)
        except importlib.metadata.PackageNotFoundError:
            actual = 'not installed'
        require(actual == wanted, f'{name}: need {wanted}, found {actual}; run python -m pip install -r requirements-sonix.lock.')
    require(output('arm-none-eabi-gcc', '-dumpfullversion') == '13.2.1', 'ARM GCC 13.2.1 is required; see docs/BUILD.md.')
    for tool in ('ld', 'nm', 'objdump', 'objcopy', 'size'):
        require(output('arm-none-eabi-' + tool, '--version').splitlines()[0].endswith(' 2.42'),
                'ARM binutils 2.42 are required; see docs/BUILD.md.')
    macros = output('arm-none-eabi-gcc', '-dM', '-E', '-include', '_newlib_version.h', '-', input='')
    require('#define _NEWLIB_VERSION "4.4.0"' in macros, 'newlib 4.4.0 headers are required.')
    for library in ('libc_nano.a', 'nano.specs'):
        require(Path(output('arm-none-eabi-gcc', '-print-file-name=' + library)).is_file(), 'Missing newlib ' + library)
    require((ROOT / '.git').exists(), 'Build from a Git checkout with pinned submodules; see docs/BUILD.md.')
    revisions = {}
    for name in DEPENDENCIES:
        require((ROOT / name / '.git').exists(), 'Initialize dependencies: git submodule update --init ' + ' '.join(DEPENDENCIES))
        entry = output('git', 'ls-tree', 'HEAD', name).split()
        require(len(entry) >= 3 and entry[0] == '160000', 'Missing pinned gitlink: ' + name)
        actual = output('git', '-C', str(ROOT / name), 'rev-parse', 'HEAD')
        require(actual == entry[2], 'Wrong dependency revision: ' + name + '; git submodule update --init ' + name)
        require(not output('git', '-C', str(ROOT / name), 'diff', 'HEAD', '--name-only', '--ignore-submodules=all'),
                'Modified dependency source: ' + name)
        revisions[name] = actual
    return revisions


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Check prerequisites without building')
    parser.add_argument('--diagnostic', action='store_true',
                        help='Build the diagnostic variant (K8_BLUETOOTH_DEBUG=yes); never a release image')
    args = parser.parse_args()
    flags = FLAGS + (['K8_BLUETOOTH_DEBUG=yes'] if args.diagnostic else [])
    revisions = preflight()
    if args.check:
        print('PASS: production prerequisites and pinned dependencies')
        return
    kind = 'k8-diagnostic' if args.diagnostic else 'k8-production'
    parent = ROOT / '.build' / kind
    parent.mkdir(parents=True, exist_ok=True)
    build = Path(tempfile.mkdtemp(prefix=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ-'), dir=parent))
    destination = ROOT / 'dist' / kind / build.name
    destination.mkdir(parents=True, exist_ok=False)
    relative_build = build.relative_to(ROOT).as_posix()
    # COPY=true suppresses QMK's two post-build copies into the repository root.
    # It changes no compiler option; accepted root-level images stay untouched.
    command = ['make', 'keychron/k8/rgb/ansi:custom', *flags, 'BUILD_DIR=' + relative_build, 'COPY=true', '-j4']
    print('Building', kind, '; log:', build.relative_to(ROOT) / 'build.log', flush=True)
    with (build / 'build.log').open('w') as log:
        result = subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        print('\n'.join((build / 'build.log').read_text().splitlines()[-35:]), file=sys.stderr)
        raise ValueError('Build failed; see ' + str(build.relative_to(ROOT) / 'build.log'))
    elf, binary = build / (TARGET + '.elf'), build / (TARGET + '.bin')
    warnings = sorted({line.strip() for line in (build / 'build.log').read_text(errors='replace').splitlines()
                       if 'warning:' in line})
    if warnings:
        raise ValueError('Compiler warnings in build:\n' + '\n'.join(warnings))
    check = [sys.executable, str(ROOT / 'util/check_k8_production.py'), '--elf', str(elf), '--bin', str(binary)]
    validation = json.loads(output(*check, *(['--diagnostic'] if args.diagnostic else [])))
    name = 'keychron-k8-diagnostic.bin' if args.diagnostic else 'keychron-k8-production.bin'
    shutil.copyfile(binary, destination / name)
    (destination / 'VALIDATION.json').write_text(json.dumps(validation, indent=2) + '\n')
    metadata = dict(commit=output('git', 'rev-parse', 'HEAD'),
                    tracked_source_dirty=bool(output('git', 'status', '--porcelain', '--untracked-files=no')),
                    command=command, python=sys.version.split()[0],
                    gcc=output('arm-none-eabi-gcc', '--version').splitlines()[0], dependencies=revisions,
                    generated_version_header=(ROOT / 'quantum/version.h').read_text(),
                    elf=elf.relative_to(ROOT).as_posix(), diagnostic=args.diagnostic, hardware_accepted=False,
                    note='A local build; hardware acceptance is recorded per release in docs/PROJECT_STATUS.md.')
    (destination / 'BUILD_INFO.json').write_text(json.dumps(metadata, indent=2) + '\n')
    paths = sorted(p for p in destination.iterdir() if p.is_file())
    (destination / 'SHA256SUMS').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest() + '  ' + p.name + '\n' for p in paths))
    print(json.dumps(validation, indent=2))
    print('Artifacts:', destination.relative_to(ROOT))
    print('ELF retained locally:', elf.relative_to(ROOT))
    print('No flashing, release publication or replacement of accepted images performed.')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit('ERROR: ' + str(error))
