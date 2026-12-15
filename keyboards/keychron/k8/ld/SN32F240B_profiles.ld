/* Functional profiles: qualified PG-only backend, explicit Cable sessions.
 * Derived from ChibiOS SN32F240B.ld, Copyright (C) 2006..2018 Giovanni
 * Di Sirio, Apache License 2.0 (http://www.apache.org/licenses/LICENSE-2.0).
 * A linker region is not a hardware erase/write protection boundary.
 */
MEMORY
{
    flash0 (rx) : org = 0x00000000, len = 0xF000
    profiles (rx) : org = 0x0000F000, len = 0x0A00
    qmk_eeprom (rx) : org = 0x0000FA00, len = 0x05C0
    service (rx) : org = 0x0000FFC0, len = 0x003C
    flagrom (rx) : org = 0x0000FFFC, len = 4
    flash1 (rx) : org = 0, len = 0
    flash2 (rx) : org = 0, len = 0
    flash3 (rx) : org = 0, len = 0
    flash4 (rx) : org = 0, len = 0
    flash5 (rx) : org = 0, len = 0
    flash6 (rx) : org = 0, len = 0
    flash7 (rx) : org = 0, len = 0
    ram0 (wx) : org = 0x20000000, len = 8k
    ram1 (wx) : org = 0, len = 0
    ram2 (wx) : org = 0, len = 0
    ram3 (wx) : org = 0, len = 0
    ram4 (wx) : org = 0, len = 0
    ram5 (wx) : org = 0, len = 0
    ram6 (wx) : org = 0, len = 0
    ram7 (wx) : org = 0, len = 0
}
REGION_ALIAS("VECTORS_FLASH", flash0);
REGION_ALIAS("VECTORS_FLASH_LMA", flash0);
REGION_ALIAS("XTORS_FLASH", flash0);
REGION_ALIAS("XTORS_FLASH_LMA", flash0);
REGION_ALIAS("TEXT_FLASH", flash0);
REGION_ALIAS("TEXT_FLASH_LMA", flash0);
REGION_ALIAS("RODATA_FLASH", flash0);
REGION_ALIAS("RODATA_FLASH_LMA", flash0);
REGION_ALIAS("VARIOUS_FLASH", flash0);
REGION_ALIAS("VARIOUS_FLASH_LMA", flash0);
REGION_ALIAS("RAM_INIT_FLASH_LMA", flash0);
REGION_ALIAS("MAIN_STACK_RAM", ram0);
REGION_ALIAS("PROCESS_STACK_RAM", ram0);
REGION_ALIAS("DATA_RAM", ram0);
REGION_ALIAS("DATA_RAM_LMA", flash0);
REGION_ALIAS("BSS_RAM", ram0);
REGION_ALIAS("HEAP_RAM", ram0);
INCLUDE rules.ld

__profiles_start__ = ORIGIN(profiles);
__profiles_end__ = ORIGIN(profiles) + LENGTH(profiles);
__qmk_eeprom_start__ = ORIGIN(qmk_eeprom);
__qmk_eeprom_end__ = ORIGIN(qmk_eeprom) + LENGTH(qmk_eeprom);
_flag_start = ORIGIN(flagrom);

SECTIONS
{
    .flag _flag_start : { KEEP(*(.flag)) } > flagrom
    /* These sections are forbidden even if a future object requests them.
     * Do not reserve payload with loadable FF/00 arrays: BIN would write it. */
    .profile_payload : { KEEP(*(.profile_payload .profile_payload.*)) } > profiles
    .eeprom_payload : { KEEP(*(.eeprom_payload .eeprom_payload.*)) } > qmk_eeprom
    .service_payload : { KEEP(*(.service_payload .service_payload.*)) } > service
    .linker_stubs : { *(.vfp11_veneer .v4_bx .iplt .rel.iplt .igot.plt) } > flash0
    /* GCC 13 debug metadata: non-allocating, deliberately outside Flash. */
    .ARM.attributes 0 : { *(.ARM.attributes) }
    .comment 0 : { *(.comment) }
    .debug_info 0 : { *(.debug_info .gnu.linkonce.wi.*) }
    .debug_abbrev 0 : { *(.debug_abbrev) }
    .debug_aranges 0 : { *(.debug_aranges) }
    .debug_frame 0 : { *(.debug_frame) }
    .debug_line 0 : { *(.debug_line) }
    .debug_line_str 0 : { *(.debug_line_str) }
    .debug_str 0 : { *(.debug_str) }
    .debug_loc 0 : { *(.debug_loc) }
    .debug_loclists 0 : { *(.debug_loclists) }
    .debug_ranges 0 : { *(.debug_ranges) }
    .debug_rnglists 0 : { *(.debug_rnglists) }
    /DISCARD/ : { *(.note.GNU-stack) }
}
ASSERT(ORIGIN(flash0) == 0 && LENGTH(flash0) == 0xF000, "application map changed")
ASSERT(__flash0_free__ <= ORIGIN(profiles), "application LMA overlaps profiles")
ASSERT(ORIGIN(flash0) + LENGTH(flash0) == ORIGIN(profiles), "application/profile gap or overlap")
ASSERT(LENGTH(profiles) == 2560 && __profiles_end__ == ORIGIN(qmk_eeprom), "profile/EEPROM map mismatch")
ASSERT(LENGTH(qmk_eeprom) == 1472 && __qmk_eeprom_end__ == ORIGIN(service), "EEPROM/service map mismatch")
ASSERT(ORIGIN(service) + LENGTH(service) == ORIGIN(flagrom), "service/flag map mismatch")
ASSERT(ORIGIN(flagrom) + LENGTH(flagrom) == 0x10000, "Flash end mismatch")
ASSERT((ORIGIN(profiles) % 64) == 0 && (LENGTH(profiles) % 64) == 0, "profile page alignment")
ASSERT((ORIGIN(qmk_eeprom) % 64) == 0 && (LENGTH(qmk_eeprom) % 64) == 0, "EEPROM page alignment")
ASSERT(ORIGIN(service) == 0xFFC0, "last page moved")
ASSERT(SIZEOF(.profile_payload) == 0, "profile partition must have no image payload")
ASSERT(SIZEOF(.eeprom_payload) == 0, "EEPROM must have no image payload")
ASSERT(SIZEOF(.service_payload) == 0, "service page must have no image payload")
ASSERT(SIZEOF(.linker_stubs) == 0, "unexpected stubs require map review on Cortex-M0")
ASSERT(ADDR(.flag) == 0xFFFC && LOADADDR(.flag) == 0xFFFC && SIZEOF(.flag) == 4, "service flag moved or resized")
ASSERT(__heap_base__ <= __heap_end__ && __heap_end__ <= ORIGIN(ram0) + LENGTH(ram0), "SRAM overflow")

ASSERT(SIZEOF(.mstack)==1024 && SIZEOF(.pstack)==2048, "stack reservations changed")
ASSERT(!DEFINED(FLASH_EraseSector) && !DEFINED(FLASH_ProgramPage) && !DEFINED(FLASH_ProgramDWord), "unqualified Flash API linked")
ASSERT(DEFINED(stock_pg_replace64) && DEFINED(k8_profile_replace), "qualified profile backend missing")

ASSERT(!DEFINED(EEPROM_Erase), "physical QMK EEPROM is forbidden")
ASSERT(__k8_forbid_flash_writes==0 && __k8_qualified_pg_profiles==1, "profile write admission missing")
