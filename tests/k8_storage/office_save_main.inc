int main(void){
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
