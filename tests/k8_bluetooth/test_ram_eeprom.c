#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
void eeprom_driver_init(void);
void eeprom_driver_erase(void);
void eeprom_read_block(void *,const void *,size_t);
void eeprom_write_block(const void *,void *,size_t);
int main(void) {
    uint8_t buf[80], input[80];for(unsigned i=0;i<80;++i)input[i]=(uint8_t)(i+1);
    eeprom_driver_init();memset(buf,255,sizeof(buf));eeprom_read_block(buf,0,80);
    for(unsigned i=0;i<80;++i)assert(!buf[i]);
    eeprom_write_block(input,0,80);eeprom_read_block(buf,0,80);
    assert(!memcmp(buf,input,64));for(unsigned i=64;i<80;++i)assert(!buf[i]);
    eeprom_write_block(input,(void *)(uintptr_t)63,SIZE_MAX);
    eeprom_read_block(buf,(void *)(uintptr_t)63,2);assert(buf[0]==1 && buf[1]==0);
    for(uintptr_t offset=64;offset<256;++offset) {
        eeprom_write_block(input,(void *)offset,80);memset(buf,255,80);eeprom_read_block(buf,(void *)offset,80);
        for(unsigned i=0;i<80;++i)assert(!buf[i]);
    }
    eeprom_write_block(input,(void *)UINTPTR_MAX,80);eeprom_read_block(buf,(void *)UINTPTR_MAX,80);
    for(unsigned i=0;i<80;++i)assert(!buf[i]);
    eeprom_write_block(NULL,0,1);eeprom_read_block(NULL,0,1);eeprom_read_block(NULL,0,0);
    eeprom_driver_erase();eeprom_read_block(buf,0,64);for(unsigned i=0;i<64;++i)assert(!buf[i]);
    eeprom_write_block(input,0,35);eeprom_driver_init();eeprom_read_block(buf,0,35);
    for(unsigned i=0;i<35;++i)assert(!buf[i]);
    puts("RAM EEPROM: logical offset0, QMK35 bytes, reset, bounds/overflow and zero-tail passed; no device backend");
}
