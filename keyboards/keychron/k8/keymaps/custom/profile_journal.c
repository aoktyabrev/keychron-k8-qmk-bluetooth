/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "profile_journal.h"
#include <string.h>
static bool newer(uint32_t a,uint32_t b) { return a!=b && a-b<0x80000000u; }
static uint32_t address(uint8_t position) { return STOCK_PG_START+(uint32_t)position*PROFILE_SEALED_BYTES; }
static void read_bytes(const profile_journal_io_t *io,uint32_t address_,uint8_t *p,unsigned count) {
    for(unsigned i=0;i<count;i+=4)profile_put32(p+i,io->read(address_+i));
}
static bool read_record(const profile_journal_io_t *io,uint8_t position,profile_record_t *record) {
    uint32_t seal[16];
    read_bytes(io,address(position),record->bytes,320);
    read_bytes(io,address(position)+320,(uint8_t *)seal,64);
    return profile_sealed_valid(record,seal);
}
static bool meta_valid(const uint32_t page[16]) {
    const uint8_t *p=(const uint8_t *)page;
    if(memcmp(p,"K8A2",4)||p[4]!=2||p[5]>=4||p[6]||p[7]||memcmp(p+60,"ACT2",4))return false;
    for(unsigned i=12;i<56;++i)if(p[i])return false;
    return profile_get32(p+56)==profile_crc32(p,56);
}
/* A sealed record is the unit of trust: a torn write never validates, so
 * mount only refuses generation sets that cannot be ordered (half-range wrap).
 * Equal generations keep the lowest position. Metadata pages that name a slot
 * without a record still advance the metadata generation, so the next select
 * is always strictly newer than every page on the media. */
bool profile_journal_mount(profile_journal_t *j,const profile_journal_io_t *io,profile_record_t *scratch) {
    memset(j,0,sizeof(*j)); memset(j->position,255,4);
    j->active=j->meta_position=j->meta_slot=PROFILE_JOURNAL_NONE;
    uint32_t generations[6]; uint8_t valid=0;
    for(uint8_t i=0;i<6;++i) {
        if(!read_record(io,i,scratch))continue;
        uint32_t gen=profile_get32(scratch->bytes+8); uint8_t slot=scratch->bytes[12];
        generations[i]=gen;
        if(!valid || newer(gen,j->newest)){j->newest=gen;j->newest_position=i;j->active=slot;}
        valid|=1u<<i;
        if(j->position[slot]==255 || newer(gen,j->generation[slot])){j->position[slot]=i;j->generation[slot]=gen;}
    }
    for(uint8_t i=0;i<6;++i)if((valid&(1u<<i)) && j->newest-generations[i]>=0x80000000u)return false;
    for(unsigned slot=0;slot<4;++slot)if(j->position[slot]!=255)j->mask|=1u<<j->position[slot];
    uint32_t page[16], meta_gen[4]; uint8_t meta_slot[4], meta_mask=0;
    for(uint8_t i=0;i<4;++i) {
        read_bytes(io,PROFILE_SEALED_META+64u*i,(uint8_t *)page,64);
        if(!meta_valid(page))continue;
        const uint8_t *p=(const uint8_t *)page;
        meta_gen[i]=profile_get32(p+8);meta_slot[i]=p[5];
        if(!meta_mask || newer(meta_gen[i],j->meta_generation)){j->meta_generation=meta_gen[i];j->meta_position=i;j->meta_slot=p[5];}
        meta_mask|=1u<<i;
    }
    for(uint8_t i=0;i<4;++i)if((meta_mask&(1u<<i)) && j->meta_generation-meta_gen[i]>=0x80000000u)return false;
    /* Boot profile: the newest metadata page whose slot still has a record,
     * otherwise the newest record. */
    bool found=false;uint32_t best=0;
    for(uint8_t i=0;i<4;++i)
        if((meta_mask&(1u<<i)) && j->position[meta_slot[i]]!=255 && (!found || newer(meta_gen[i],best))) {
            best=meta_gen[i];j->active=meta_slot[i];found=true;
        }
    j->mounted=true;return true;
}
bool profile_journal_load(const profile_journal_t *j,const profile_journal_io_t *io,uint8_t slot,profile_record_t *out) {
    return j->mounted && slot<4 && j->position[slot]!=255 && read_record(io,j->position[slot],out) &&
           out->bytes[12]==slot && profile_get32(out->bytes+8)==j->generation[slot];
}
bool profile_journal_same(const profile_journal_t *j,const profile_journal_io_t *io,profile_record_t *record) {
    if(!j->mounted || !profile_v2_validate(record))return false;
    uint8_t slot=record->bytes[12];if(j->position[slot]==255)return false;
    uint32_t gen=profile_get32(record->bytes+8);profile_put32(record->bytes+8,j->generation[slot]);
    profile_put32(record->bytes+312,profile_crc32(record->bytes,312));
    bool equal=true;
    for(unsigned i=0;i<320;i+=4)if(io->read(address(j->position[slot])+i)!=profile_get32(record->bytes+i)){equal=false;break;}
    uint32_t seal[16];read_bytes(io,address(j->position[slot])+320,(uint8_t *)seal,64);
    equal=equal && profile_sealed_valid(record,seal);
    profile_put32(record->bytes+8,gen);profile_put32(record->bytes+312,profile_crc32(record->bytes,312));return equal;
}
bool profile_journal_select(profile_journal_t *j,const profile_journal_io_t *io,uint8_t slot) {
    if(!j->mounted || slot>=4 || j->position[slot]==255)return false;
    if(profile_journal_is_active(j,slot))return true;
    uint32_t page[16]={0};uint8_t *p=(uint8_t *)page;
    memcpy(p,"K8A2",4);p[4]=2;p[5]=slot;
    uint32_t gen=j->meta_position==255?0:j->meta_generation+1;
    profile_put32(p+8,gen);profile_put32(p+56,profile_crc32(p,56));memcpy(p+60,"ACT2",4);
    uint8_t pos=j->meta_position==255?0:(j->meta_position+1)%4;
    if(io->replace(io->context,PROFILE_SEALED_META+64u*pos,page)!=STOCK_PG_OK){j->mounted=false;return false;}
    for(unsigned i=0;i<16;++i)if(io->read(PROFILE_SEALED_META+64u*pos+4u*i)!=page[i]){j->mounted=false;return false;}
    j->meta_position=pos;j->meta_generation=gen;j->meta_slot=j->active=slot;return true;
}
bool profile_journal_is_active(const profile_journal_t *j,uint8_t slot) {
    return j->mounted && j->meta_position!=255 && j->meta_slot==slot && j->active==slot;
}
static bool blank(const profile_journal_io_t *io,uint32_t page) {
    uint32_t first=io->read(page);
    if(first!=0 && first!=0xFFFFFFFFu)return false;
    for(unsigned i=4;i<64;i+=4)if(io->read(page+i)!=first)return false;
    return true;
}
bool profile_journal_reset(profile_journal_t *j,const profile_journal_io_t *io,profile_record_t *scratch) {
    static const uint32_t zero[16];
    j->mounted=false;
    /* Seals first: an interrupted reset leaves metadata that names missing
     * records, which mount already ignores. */
    for(uint8_t i=0;i<4+PROFILE_SEALED_COUNT;++i) {
        uint32_t page=i<PROFILE_SEALED_COUNT?address(i)+320u:PROFILE_SEALED_META+64u*(i-PROFILE_SEALED_COUNT);
        if(blank(io,page))continue;
        if(io->replace(io->context,page,zero)!=STOCK_PG_OK)return false;
        for(unsigned k=0;k<64;k+=4)if(io->read(page+k))return false;
    }
    return profile_journal_mount(j,io,scratch) && !j->mask && j->meta_position==PROFILE_JOURNAL_NONE;
}
bool profile_journal_save(profile_journal_t *j,const profile_journal_io_t *io,profile_record_t *record) {
    if(!j->mounted || !profile_v2_validate(record))return false;
    uint8_t slot=record->bytes[12];
    if(profile_journal_same(j,io,record))return profile_journal_select(j,io,slot);
    uint32_t gen=j->mask?j->newest+1:0;
    if(profile_get32(record->bytes+8)!=gen)return false;
    uint8_t dest=j->mask?(j->newest_position+1)%6:0;
    for(unsigned i=0;i<6 && (j->mask&(1u<<dest));++i)dest=(dest+1)%6;
    if(j->mask&(1u<<dest))return false;
    if(profile_sealed_write_io(io->replace,io->context,dest,j->mask,record)!=STOCK_PG_OK){j->mounted=false;return false;}
    if(j->position[slot]!=255)j->mask&=~(1u<<j->position[slot]);
    j->position[slot]=dest;j->mask|=1u<<dest;j->generation[slot]=j->newest=gen;j->newest_position=dest;
    return profile_journal_select(j,io,slot);
}
