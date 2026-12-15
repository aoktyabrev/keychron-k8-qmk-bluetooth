/* SPDX-License-Identifier: GPL-2.0-or-later
 * Serialization only. A qualified backend must program a fresh record, verify
 * the body, then finalize commit. No Flash address or operation is used here.
 */
#include "profile_v2.h"
#include <string.h>
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v){for(uint8_t i=0;i<4;++i)p[i]=v>>(8*i);}
bool profile_v2_encode(profile_record_t *out,const RGB colors[PROFILE_LED_COUNT],const profile_v2_info_t *info){
    if(!out||!colors||!info||info->slot>=PROFILE_COUNT||info->mode>PROFILE_V2_MODE_MAX||(info->flags&~7u))return false;
    uint8_t *p=out->bytes;memset(p,0,PROFILE_RECORD_BYTES);memcpy(p,"K8RP",4);
    p[4]=PROFILE_V2_VERSION;p[6]=PROFILE_LED_COUNT;put32(p+8,info->generation);
    p[12]=info->slot;p[13]=info->brightness;p[14]=info->flags;p[15]=info->mode;
    for(uint8_t i=0;i<PROFILE_LED_COUNT;++i){p[16+3*i]=colors[i].r;p[17+3*i]=colors[i].g;p[18+3*i]=colors[i].b;}
    p[277]=info->hue;p[278]=info->saturation;p[279]=info->speed;
    put32(p+PROFILE_CRC_OFFSET,profile_crc32(p,PROFILE_CRC_OFFSET));memcpy(p+PROFILE_COMMIT_OFFSET,"OKP2",4);
    return true;
}
bool profile_v2_validate(const profile_record_t *record){
    if(!record)return false;
    const uint8_t *p=record->bytes;
    if(memcmp(p,"K8RP",4)||p[4]!=PROFILE_V2_VERSION||p[5]||p[6]!=PROFILE_LED_COUNT||p[7]||
       p[12]>=PROFILE_COUNT||(p[14]&~7u)||p[15]>PROFILE_V2_MODE_MAX||memcmp(p+PROFILE_COMMIT_OFFSET,"OKP2",4))return false;
    for(uint16_t i=280;i<PROFILE_CRC_OFFSET;++i)if(p[i])return false;
    return get32(p+PROFILE_CRC_OFFSET)==profile_crc32(p,PROFILE_CRC_OFFSET);
}
bool profile_v2_decode(const profile_record_t *record,RGB colors[PROFILE_LED_COUNT],profile_v2_info_t *info){
    if(!colors||!info||!profile_v2_validate(record))return false;
    const uint8_t *p=record->bytes;
    for(uint8_t i=0;i<PROFILE_LED_COUNT;++i){colors[i].r=p[16+3*i];colors[i].g=p[17+3*i];colors[i].b=p[18+3*i];}
    /* Explicit field assignment; no unspecified padding is serialized. */
    info->generation=get32(p+8);info->slot=p[12];info->brightness=p[13];info->flags=p[14];
    info->mode=p[15];info->hue=p[277];info->saturation=p[278];info->speed=p[279];return true;
}
