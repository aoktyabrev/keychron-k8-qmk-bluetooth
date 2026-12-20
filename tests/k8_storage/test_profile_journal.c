/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "profile_journal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t flash[65536], image[65536];
static unsigned operations,wear[40];
static int failure=-1,prefix;
static uint32_t read32(uint32_t address) {uint32_t v;assert(address>=0xF000 && address+4<=0xFA00 && !(address&3));memcpy(&v,flash+address,4);return v;}
static stock_pg_result_t replace(void *ctx,uint32_t address,const uint32_t page[16]) {
    (void)ctx;assert(address>=0xF000 && address+64<=0xFA00 && !(address&63));
    ++wear[(address-0xF000)/64];
    if((int)operations++==failure){memcpy(flash+address,page,prefix);return STOCK_PG_CONTROLLER;}
    memcpy(flash+address,page,64);return STOCK_PG_OK;
}
static const profile_journal_io_t io={read32,replace,0};
static profile_record_t scratch;
static void encode(uint8_t slot,uint32_t generation,uint8_t value) {
    RGB colors[87];for(unsigned i=0;i<87;++i){colors[i].r=value;colors[i].g=i;colors[i].b=255-value;}
    profile_v2_info_t info={.generation=generation,.slot=slot,.brightness=value,.hue=value+1,.saturation=255,.speed=88,.mode=41,.flags=7};
    assert(profile_v2_encode(&scratch,colors,&info));
}
static void save(profile_journal_t *j,uint8_t slot,uint8_t value) {
    encode(slot,j->mask?j->newest+1:0,value);assert(profile_journal_save(j,&io,&scratch));
}
static uint8_t value(profile_journal_t *j,uint8_t slot) {
    assert(profile_journal_load(j,&io,slot,&scratch));return scratch.bytes[13];
}
int main(void) {
    profile_journal_t j;
    memset(flash,0xA5,sizeof(flash));memset(flash+0xF000,0,2560);
    assert(profile_journal_mount(&j,&io,&scratch) && j.mask==0 && j.active==255 && operations==0);
    assert(!profile_journal_load(&j,&io,0,&scratch));
    for(uint8_t slot=0;slot<4;++slot)save(&j,slot,20+slot);
    assert(profile_journal_mount(&j,&io,&scratch) && j.active==3);
    for(unsigned slot=0;slot<4;++slot)assert(value(&j,slot)==20+slot);
    unsigned old=operations;save(&j,3,23);assert(operations==old);
    assert(profile_journal_select(&j,&io,3) && operations==old);
    assert(profile_journal_select(&j,&io,0) && operations==old+1);
    assert(profile_journal_mount(&j,&io,&scratch) && j.active==0);
    /* Include stale seals in victim positions, not just initially empty media. */
    for(unsigned i=0;i<12;++i)save(&j,0,40+i);
    memcpy(image,flash,sizeof(image));
    const uint8_t values[4]={51,21,22,23};
    unsigned cuts=0;
    for(int operation=0;operation<8;++operation)for(int cut=0;cut<=64;++cut) {
        memcpy(flash,image,sizeof(flash));failure=-1;operations=0;
        assert(profile_journal_mount(&j,&io,&scratch));
        encode(2,j.newest+1,99);failure=operation;prefix=cut;
        assert(!profile_journal_save(&j,&io,&scratch));
        failure=-1;unsigned before=operations;
        assert(profile_journal_mount(&j,&io,&scratch));assert(operations==before);
        assert(j.active==0 || j.active==2);
        for(unsigned slot=0;slot<4;++slot) {
            uint8_t actual=value(&j,slot);
            assert(actual==values[slot] || (slot==2 && actual==99));
        }
        assert(!memcmp(flash,image,0xF000));
        assert(!memcmp(flash+0xFA00,image+0xFA00,1536));
        ++cuts;
    }
    memcpy(flash,image,sizeof(flash));failure=-1;operations=0;memset(wear,0,sizeof(wear));
    assert(profile_journal_mount(&j,&io,&scratch));
    for(unsigned i=0;i<60;++i)save(&j,0,80+i);
    unsigned low=1000,high=0;
    for(unsigned position=0;position<6;++position) {
        if(position==j.position[1] || position==j.position[2] || position==j.position[3])continue;
        unsigned n=wear[position*6];if(n<low)low=n;if(n>high)high=n;
    }
    assert(high-low<=1);
    for(unsigned slot=1;slot<4;++slot)assert(value(&j,slot)==20+slot);
    /* Serial wrap and refusal of equal/half-window/cyclic generations. */
    memset(flash+0xF000,0,2560);uint32_t wrap[4]={0xFFFFFFFEu,0xFFFFFFFFu,0,1};
    for(unsigned slot=0;slot<4;++slot){encode(slot,wrap[slot],slot+1);assert(profile_sealed_write_io(replace,0,slot,0,&scratch)==STOCK_PG_OK);}
    assert(profile_journal_mount(&j,&io,&scratch) && j.newest==1);save(&j,0,7);
    assert(profile_journal_mount(&j,&io,&scratch) && value(&j,0)==7 && j.active==0);
    memset(flash+0xF000,0,2560);
    encode(0,0,1);assert(profile_sealed_write_io(replace,0,0,0,&scratch)==STOCK_PG_OK);
    encode(1,0,2);assert(profile_sealed_write_io(replace,0,1,0,&scratch)==STOCK_PG_OK);
    /* Equal generations are ordered by position; the next save is newer than both. */
    assert(profile_journal_mount(&j,&io,&scratch) && j.newest==0 && j.active==0 && j.mask==3);
    assert(value(&j,0)==1 && value(&j,1)==2);save(&j,1,9);
    assert(profile_journal_mount(&j,&io,&scratch) && j.newest==1 && value(&j,1)==9 && j.active==1);
    memset(flash+0xF000,0,2560);
    encode(0,0,1);assert(profile_sealed_write_io(replace,0,0,0,&scratch)==STOCK_PG_OK);
    encode(1,0x80000000u,2);assert(profile_sealed_write_io(replace,0,1,0,&scratch)==STOCK_PG_OK);
    assert(!profile_journal_mount(&j,&io,&scratch));
    encode(1,0x60000000u,2);assert(profile_sealed_write_io(replace,0,1,0,&scratch)==STOCK_PG_OK);
    encode(2,0xC0000000u,3);assert(profile_sealed_write_io(replace,0,2,0,&scratch)==STOCK_PG_OK);
    assert(!profile_journal_mount(&j,&io,&scratch));
    /* Metadata naming a slot without a record: ignored for the boot choice,
     * but still counted so the next select is strictly newer. */
    memset(flash+0xF000,0,2560);
    encode(0,0,1);assert(profile_sealed_write_io(replace,0,0,0,&scratch)==STOCK_PG_OK);
    encode(1,1,2);assert(profile_sealed_write_io(replace,0,1,0,&scratch)==STOCK_PG_OK);
    assert(profile_journal_mount(&j,&io,&scratch) && profile_journal_select(&j,&io,0));
    uint8_t meta[64];memcpy(meta,flash+PROFILE_SEALED_META,64);
    meta[5]=3;meta[8]=9;uint32_t crc=profile_crc32(meta,56);memcpy(meta+56,&crc,4);
    memcpy(flash+PROFILE_SEALED_META+64,meta,64);
    assert(profile_journal_mount(&j,&io,&scratch) && j.active==0 && j.meta_generation==9 && j.meta_slot==3);
    assert(!profile_journal_is_active(&j,0));
    old=operations;assert(profile_journal_select(&j,&io,0) && operations==old+1);
    assert(profile_journal_mount(&j,&io,&scratch) && j.meta_generation==10 && j.active==0 && profile_journal_is_active(&j,0));
    assert(profile_journal_select(&j,&io,1));
    assert(profile_journal_mount(&j,&io,&scratch) && j.active==1);
    /* Reset: seals and metadata invalidated with read-back; blank pages are not rewritten. */
    memcpy(image,flash,sizeof(image));old=operations;
    assert(profile_journal_reset(&j,&io,&scratch) && j.mounted && !j.mask && j.active==255);
    assert(operations==old+2+4); /* two record seals, four metadata pages */
    assert(!memcmp(flash,image,0xF000) && !memcmp(flash+0xFA00,image+0xFA00,1536));
    old=operations;assert(profile_journal_reset(&j,&io,&scratch) && operations==old);
    memset(flash+0xF000,0xFF,2560);assert(profile_journal_reset(&j,&io,&scratch) && operations==old);
    /* Reset recovers an area mount refuses, and reports a failed page. */
    memset(flash+0xF000,0,2560);
    encode(0,0,1);assert(profile_sealed_write_io(replace,0,0,0,&scratch)==STOCK_PG_OK);
    encode(1,0x80000000u,2);assert(profile_sealed_write_io(replace,0,1,0,&scratch)==STOCK_PG_OK);
    assert(!profile_journal_mount(&j,&io,&scratch));
    failure=operations;prefix=0;assert(!profile_journal_reset(&j,&io,&scratch) && !j.mounted);failure=-1;
    assert(profile_journal_reset(&j,&io,&scratch) && !j.mask);
    save(&j,2,5);assert(profile_journal_mount(&j,&io,&scratch) && j.active==2 && value(&j,2)==5);
    printf("Journal PASS: four protected profiles, settings/CRC/seal, %u modeled prefix cuts, metadata old/new, no-op suppression, wear rotation, wrap/half-window refusal, equal-generation order, dangling metadata, reset; no hardware claim\n",cuts);
}
