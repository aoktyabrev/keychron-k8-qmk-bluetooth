/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "profile_v2.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static void crc(profile_record_t *r){uint32_t n=profile_crc32(r->bytes,PROFILE_CRC_OFFSET);for(unsigned i=0;i<4;i++)r->bytes[312+i]=n>>(8*i);}
int main(void){
 RGB input[87],output[87],previous[87];for(unsigned i=0;i<87;i++){input[i].r=i;input[i].g=255-i;input[i].b=i*3;}
 profile_record_t r,copy;profile_v2_info_t info={.generation=0xffffffff,.slot=3,.brightness=255,.hue=201,.saturation=133,.speed=72,.mode=41,.flags=7},decoded;
 assert(profile_v2_encode(&r,input,&info));assert(profile_v2_validate(&r));assert(!profile_record_validate(&r));
 assert(profile_v2_decode(&r,output,&decoded));assert(!memcmp(input,output,sizeof input));
 assert(decoded.generation==info.generation && decoded.slot==3 && decoded.mode==41 && decoded.flags==7 && decoded.brightness==255 && decoded.hue==201 && decoded.saturation==133 && decoded.speed==72);
 for(unsigned i=0;i<320;i++)for(unsigned bit=0;bit<8;bit++){copy=r;copy.bytes[i]^=1u<<bit;assert(!profile_v2_validate(&copy));}
 for(unsigned cut=0;cut<320;cut++){copy=r;memset(copy.bytes+cut,0,320-cut);assert(!profile_v2_validate(&copy));}
 memcpy(previous,output,sizeof output);copy=r;copy.bytes[4]=1;assert(!profile_v2_decode(&copy,output,&decoded));assert(!memcmp(output,previous,sizeof output));
 for(unsigned slot=0;slot<4;slot++)for(unsigned mode=0;mode<=41;mode++)for(unsigned flags=0;flags<8;flags++){
  info.slot=slot;info.mode=mode;info.flags=flags;info.brightness=mode?255:0;assert(profile_v2_encode(&r,input,&info));assert(profile_v2_decode(&r,output,&decoded));assert(decoded.slot==slot && decoded.mode==mode && decoded.flags==flags && !memcmp(input,output,sizeof input));
 }
 info.slot=4;assert(!profile_v2_encode(&copy,input,&info));info.slot=0;info.mode=42;assert(!profile_v2_encode(&copy,input,&info));info.mode=1;info.flags=8;assert(!profile_v2_encode(&copy,input,&info));
 copy=r;copy.bytes[14]=8;crc(&copy);assert(!profile_v2_validate(&copy));copy=r;copy.bytes[280]=1;crc(&copy);assert(!profile_v2_validate(&copy));
 assert(!profile_v2_encode(NULL,input,&info));assert(!profile_v2_validate(NULL));assert(!profile_v2_decode(&r,NULL,&decoded));
 puts("Profile v2 PASS: four slots, 87 raw RGB, settings/lock/sleep, versions/CRC/commit, malformed/torn data, 1344 settings combinations and unchanged failure output; no device backend");
}
