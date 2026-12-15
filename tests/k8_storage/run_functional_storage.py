#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import subprocess,tempfile
ROOT=Path(__file__).resolve().parents[2];KEY=ROOT/'keyboards/keychron/k8/keymaps/custom'
with tempfile.TemporaryDirectory(prefix='k8-journal-') as temp:
    flags=['gcc','-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie','-I'+str(KEY),'-I'+str(ROOT/'quantum')]
    out=Path(temp)/'journal'
    subprocess.run(flags+[str(Path(__file__).with_name('test_profile_journal.c')),*[str(KEY/(n+'.c')) for n in ('profile_journal','profile_sealed','profile_v2','profile_storage','stock_pg')],'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
    out=Path(temp)/'session'
    flags=['gcc','-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie','-DK8_PROFILE_STORAGE','-DK8_STOCK_PG_QUALIFICATION',
           '-I'+str(Path(__file__).parent/'session_stubs'),'-I'+str(KEY),'-I'+str(ROOT/'keyboards/keychron/k8/bluetooth'),'-I'+str(ROOT/'quantum')]
    subprocess.run(flags+[str(Path(__file__).with_name('test_profile_session.c')),str(KEY/'profile_session.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
    out=Path(temp)/'profiles-ui'
    subprocess.run(flags+[str(Path(__file__).with_name('test_rgb_profiles.c')),*[str(KEY/(n+'.c')) for n in ('rgb_profiles','profile_journal','profile_sealed','profile_v2','profile_storage','stock_pg')],'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
