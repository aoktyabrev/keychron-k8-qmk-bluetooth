#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright 2026 Artem Oktyabrev
"""Assemble a K8 release package from a validated production build.

Input: a `dist/k8-production/<run>` directory made by util/build_k8_production.py
from a clean checkout of the tagged release commit, plus the Windows hidapi
wheels pinned in requirements-rgb.txt. Output, under dist/release/:

  keychron-k8-<version>/            package tree (also zipped)
  keychron-k8-<version>.zip
  keychron-k8-<version>-source.tar.gz   corresponding source, libraries expanded
  SHA256SUMS.assets

Never flashes, tags, pushes or publishes.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
# Libraries the firmware build reads; googletest and vusb are expanded too so
# the archive mirrors every top-level gitlink.
LIBRARIES = ('lib/chibios', 'lib/chibios-contrib', 'lib/printf', 'lib/lufa', 'lib/googletest', 'lib/vusb')
TOP_FILES = ('README.md', 'CHANGELOG.md', 'RELEASE_NOTES.md', 'LICENSE', 'UPSTREAM_PROVENANCE.md',
             'requirements-rgb.txt', 'requirements-sonix.lock')
SCHEME_FILES = ('util/k8_rgb_schemes.py', 'util/k8_rgb_schemes.json')


def git(*args, cwd=ROOT):
    return subprocess.check_output(['git', *args], cwd=cwd, text=True).strip()


def require(condition, message):
    if not condition:
        raise SystemExit('ERROR: ' + message)


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def copy(source, destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, destination)
    sidecar = Path(str(source) + '.license')
    if sidecar.is_file():
        shutil.copyfile(sidecar, Path(str(destination) + '.license'))


def source_archive(version, commit, output):
    """git archive of the release commit plus every pinned library at its gitlink."""
    prefix = f'keychron-k8-{version}-source/'
    revisions = {}
    with tarfile.open(output, 'w:gz', format=tarfile.PAX_FORMAT) as archive:
        parts = [(ROOT, commit, prefix)]
        for name in LIBRARIES:
            entry = git('ls-tree', commit, name).split()
            require(len(entry) >= 3 and entry[0] == '160000', 'missing gitlink ' + name)
            require(git('rev-parse', 'HEAD', cwd=ROOT / name) == entry[2], name + ' is not at its gitlink')
            revisions[name] = entry[2]
            parts.append((ROOT / name, entry[2], prefix + name + '/'))
        for repository, revision, member_prefix in parts:
            data = subprocess.check_output(['git', 'archive', '--format=tar', '--prefix=' + member_prefix,
                                            revision], cwd=repository)
            with tarfile.open(fileobj=io.BytesIO(data)) as part:
                for member in part.getmembers():
                    archive.addfile(member, part.extractfile(member) if member.isfile() else None)
        manifest = json.dumps(dict(version=version, commit=commit, libraries=revisions,
                                   build='make keychron/k8/rgb/ansi:custom (see docs/SOURCE_ARCHIVE.md)'),
                              indent=2).encode() + b'\n'
        info = tarfile.TarInfo(prefix + 'SOURCE_PACKAGE.json')
        info.size, info.mode = len(manifest), 0o644
        archive.addfile(info, io.BytesIO(manifest))
    return revisions


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--version', required=True, help='release tag, e.g. v1.0.0-beta.3')
    parser.add_argument('--build', type=Path, required=True, help='dist/k8-production/<run> directory')
    parser.add_argument('--wheels', type=Path, required=True, help='directory with the pinned hidapi wheels')
    args = parser.parse_args()

    commit = git('rev-parse', 'HEAD')
    require(git('describe', '--tags', '--exact-match', 'HEAD') == args.version, 'HEAD is not tagged ' + args.version)
    require(not git('status', '--porcelain', '--untracked-files=no'), 'tracked files are modified')
    info = json.loads((args.build / 'BUILD_INFO.json').read_text())
    validation = json.loads((args.build / 'VALIDATION.json').read_text())
    require(info['commit'] == commit and not info['tracked_source_dirty'], 'build is not from the release commit')
    require(not info.get('diagnostic') and not validation['diagnostic'], 'diagnostic build')
    require(validation['status'] == 'PASS', 'validation did not pass')
    image = args.build / 'keychron-k8-production.bin'
    require(sha256(image) == validation['sha256'], 'BIN does not match its validation')
    require(f'"{args.version}"' in info['generated_version_header'], 'embedded version is not ' + args.version)

    out = ROOT / 'dist/release'
    name = f'keychron-k8-{args.version}'
    package = out / name
    require(not package.exists(), str(package) + ' already exists')
    package.mkdir(parents=True)

    firmware = package / 'firmware' / f'{name}.bin'
    copy(image, firmware)
    for item in TOP_FILES:
        copy(ROOT / item, package / item)
    for item in SCHEME_FILES:
        copy(ROOT / item, package / Path(item).name)
    copy(ROOT / 'util/verify_package.py', package / 'verify_package.py')
    for path in sorted((ROOT / 'docs').rglob('*')):
        if path.is_file() and not path.name.endswith('.license') and path.suffix in ('.md', '.json', '.h'):
            copy(path, package / path.relative_to(ROOT))
    shutil.copytree(ROOT / 'LICENSES', package / 'LICENSES')

    pins = set(re.findall(r'sha256:([0-9a-f]{64})', (ROOT / 'requirements-rgb.txt').read_text()))
    wheels = sorted(args.wheels.glob('*.whl'))
    require(wheels and {sha256(w) for w in wheels} == pins, 'wheels do not match requirements-rgb.txt hashes')
    for wheel in wheels:
        copy(wheel, package / 'wheels' / wheel.name)

    source = package / 'source' / f'{name}-source.tar.gz'
    source.parent.mkdir()
    revisions = source_archive(args.version, commit, source)

    build_info = dict(release=args.version, commit=commit, firmware=firmware.relative_to(package).as_posix(),
                      firmware_sha256=validation['sha256'], firmware_bytes=validation['bin_bytes'],
                      embedded_version=args.version, build_command=info['command'],
                      compiler=info['gcc'], python=info['python'], libraries=revisions,
                      validation=validation, source_archive=source.relative_to(package).as_posix(),
                      source_archive_sha256=sha256(source), debug_enabled=False,
                      hardware_acceptance='pending; recorded in docs/PROJECT_STATUS.md of a later commit')
    (package / 'BUILD_INFO.json').write_text(json.dumps(build_info, indent=2) + '\n')

    files = sorted(p for p in package.rglob('*') if p.is_file())
    (package / 'SHA256SUMS').write_text(''.join(f'{sha256(p)}  {p.relative_to(package).as_posix()}\n' for p in files))
    subprocess.run(['python3', str(package / 'verify_package.py')], check=True)

    archive = out / f'{name}.zip'
    with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as bundle:
        for path in sorted(p for p in package.rglob('*') if p.is_file()):
            bundle.write(path, Path(name) / path.relative_to(package))
    external_source = out / source.name
    shutil.copyfile(source, external_source)
    (out / 'SHA256SUMS.assets').write_text(f'{sha256(archive)}  {archive.name}\n'
                                           f'{sha256(external_source)}  {external_source.name}\n')
    print(json.dumps(dict(package=str(archive.relative_to(ROOT)), firmware_sha256=validation['sha256'],
                          source=str(external_source.relative_to(ROOT))), indent=2))


if __name__ == '__main__':
    main()
