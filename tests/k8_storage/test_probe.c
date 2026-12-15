/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "flash_probe.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
const uint8_t k8_probe_fixture[65536]={[0]=1,[0xEFFF]=2,[0xF000]=3,[0xF9FF]=4,[0xFA00]=5,[0xFFBF]=6,[0xFFC0]=7,[0xFFFF]=0xAA};
static uint32_t get(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t crc(const uint8_t *p,unsigned n){uint32_t c=~0u;while(n--){c^=*p++;for(unsigned b=0;b<8;b++)c=(c>>1)^((c&1)?0xEDB88320u:0);}return ~c;}
int main(void){
 uint8_t guard[26];memset(guard,0xA5,sizeof guard);
 for(unsigned i=0;i<=2048;i++){
  k8_flash_probe_report(guard+1);assert(guard[0]==0xA5 && guard[25]==0xA5);assert(get(guard+1)==i*32);assert(guard[22]==(i==2048));
  if(i<2048)k8_flash_probe_step();
 }
 uint8_t saved[24];memcpy(saved,guard+1,24);for(unsigned i=0;i<100;i++)k8_flash_probe_step();k8_flash_probe_report(guard+1);assert(!memcmp(saved,guard+1,24));
 const unsigned lo[]={0,0xF000,0xFA00,0xFFC0},len[]={0xF000,0xA00,0x5C0,0x40};
 for(unsigned i=0;i<4;i++)assert(get(saved+4+4*i)==crc(k8_probe_fixture+lo[i],len[i]));
 assert(saved[20]==1 && saved[22]==0x70 && !saved[23]);
 puts("Probe PASS: exact 32-byte steps, all four regions/ends/flag, complete once, bounded payload and no writes through const Flash fixture");
}
