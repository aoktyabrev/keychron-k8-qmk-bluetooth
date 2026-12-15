#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Exercise actual profile/UI/journal code with Office data and modeled Flash only."""
from pathlib import Path
import subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[2];KEY=ROOT/'keyboards/keychron/k8/keymaps/custom'
sys.path.insert(0,str(ROOT/'util'))
from k8_rgb_schemes import configuration,plan
colours,value=plan(configuration(),'office');assert value==115
values=','.join(str(v) for rgb in colours for v in rgb)
source=(Path(__file__).parent/'test_rgb_profiles.c').read_text()
injected='''int main(void){
 static const uint8_t office[261]={OFFICE_BYTES};
 profile_journal_t mounted;profile_record_t office_record;
 const profile_journal_io_t test_io={k8_profile_read,k8_profile_replace,0};
 for(unsigned blank=0;blank<2;++blank){
  memset(flash,blank?255:0,sizeof flash);writes=begins=ends=0;fail=-1;
  cable=keys_up=hw_ready=true;k8_profiles_init();
  assert(profile_journal_mount(&mounted,&test_io,&office_record) && !mounted.mask && mounted.active==255 && !writes);
  for(unsigned i=0;i<87;++i){g_openrgb_direct_mode_colors[i].r=office[i*3];g_openrgb_direct_mode_colors[i].g=office[i*3+1];g_openrgb_direct_mode_colors[i].b=office[i*3+2];}
  enabled=true;mode=41;hue=128;sat=255;val=115;speed=127;locked=sleep_disabled=false;
  command(1,true);assert(last_event==1 && writes==8 && begins==ends);
  assert(profile_journal_mount(&mounted,&test_io,&office_record) && mounted.active==1);
  memset(g_openrgb_direct_mode_colors,0,sizeof g_openrgb_direct_mode_colors);k8_profiles_init();
  for(unsigned i=0;i<87;++i)assert(g_openrgb_direct_mode_colors[i].r==office[i*3] && g_openrgb_direct_mode_colors[i].g==office[i*3+1] && g_openrgb_direct_mode_colors[i].b==office[i*3+2]);
  assert(enabled && mode==41 && hue==128 && sat==255 && val==115 && speed==127 && !locked && !sleep_disabled);
  command(1,true);assert(last_event==1 && writes==8);
 }
 puts("Office Save PASS with actual profile/UI/journal C: 00/FF blank mount, Fn+Shift+5, 87 RGB/settings, eight modeled PG, boot restore and unchanged no-op; physical guard/media state is not simulated evidence");
 writes=begins=ends=overlays=0;fail=-1;now=mods=0;cable=keys_up=hw_ready=true;
'''.replace('OFFICE_BYTES',values)
assert source.count('int main(void){')==1
source=source.replace('int main(void){',injected)
with tempfile.TemporaryDirectory(prefix='k8-office-save-') as temp:
    c=Path(temp)/'office_save.c';c.write_text(source);out=Path(temp)/'office_save'
    flags=['gcc','-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie','-DK8_PROFILE_STORAGE','-DK8_STOCK_PG_QUALIFICATION',
           '-I'+str(Path(__file__).parent/'session_stubs'),'-I'+str(KEY),'-I'+str(ROOT/'keyboards/keychron/k8/bluetooth'),'-I'+str(ROOT/'quantum')]
    subprocess.run(flags+[str(c),*[str(KEY/(name+'.c')) for name in ('rgb_profiles','profile_journal','profile_sealed','profile_v2','profile_storage','stock_pg')],'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
