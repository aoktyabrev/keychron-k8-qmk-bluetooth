# Opt-in only; ordinary USB keeps the integrated stable USB/RGB corrections.
K8_BLUETOOTH_STAGE ?= A
K8_BLUETOOTH_DEBUG ?= no
ifeq ($(filter $(K8_BLUETOOTH_STAGE),A A2 B B1 B1_RAM B2 B2_RAM C1_RAM C3A_RAM C3B_RAM FUNCTIONAL_RAM FUNCTIONAL_RGB_RAM C D E),)
    $(error K8_BLUETOOTH_STAGE must be A, A2, B, B1, B1_RAM, B2, B2_RAM, C1_RAM, C3A_RAM, C3B_RAM, FUNCTIONAL_RAM, FUNCTIONAL_RGB_RAM, C, D or E)
endif
ifneq ($(filter-out yes no,$(K8_BLUETOOTH_DEBUG)),)
    $(error K8_BLUETOOTH_DEBUG must be yes or no)
endif
ifneq ($(words $(K8_BLUETOOTH_STAGE)),1)
    $(error K8_BLUETOOTH_STAGE must be one stage)
endif
K8_BT_STAGE_A := 1
K8_BT_STAGE_A2 := 1
K8_BT_STAGE_B := 2
K8_BT_STAGE_B1 := 2
K8_BT_STAGE_B1_RAM := 2
K8_BT_STAGE_B2 := 2
K8_BT_STAGE_B2_RAM := 2
K8_BT_STAGE_C1_RAM := 2
K8_BT_STAGE_C3A_RAM := 2
K8_BT_STAGE_C3B_RAM := 2
K8_BT_STAGE_C := 3
K8_BT_STAGE_D := 4
K8_BT_STAGE_E := 5
K8_BT_STAGE_FUNCTIONAL_RAM := 5
K8_BT_STAGE_FUNCTIONAL_RGB_RAM := 5
K8_BT_STAGE_NUMBER := $(K8_BT_STAGE_$(K8_BLUETOOTH_STAGE))
OPT_DEFS += -DK8_BLUETOOTH_ENABLE -DK8_BLUETOOTH_STAGE=$(K8_BT_STAGE_NUMBER)
# The legacy ../../../ SRC escapes BUILD_DIR/obj and can share an object
# between stages. Canonicalize it only for the experimental variants.
# Preserve QMK's deferred $(PLATFORM_PATH) references while removing the legacy entry.
$(eval SRC = $(filter-out ../../../drivers/led/sn32/matrix_sn32f24xx.c,$(value SRC)))
SRC += drivers/led/sn32/matrix_sn32f24xx.c
SRC += keyboards/keychron/k8/bluetooth/bluetooth.c \
       keyboards/keychron/k8/bluetooth/bt_protocol.c \
       keyboards/keychron/k8/bluetooth/bt_transport.c \
       keyboards/keychron/k8/bluetooth/bt_spi_sn32.c \
       keyboards/keychron/k8/bluetooth/bt_state.c \
       keyboards/keychron/k8/bluetooth/bt_debug.c
EXTRAINCDIRS += keyboards/keychron/k8/bluetooth
MCU_LDSCRIPT = SN32F240B_bt
# QMK otherwise infers contrib solely from the vendor linker location.
USE_CHIBIOS_CONTRIB = yes
ifeq ($(filter $(K8_BLUETOOTH_STAGE),A A2),)
    # Existing USB suspend loop otherwise stops the foreground BT service.
    OPT_DEFS += -DNO_USB_STARTUP_CHECK
endif
ifneq ($(filter $(K8_BLUETOOTH_STAGE),E FUNCTIONAL_RAM FUNCTIONAL_RGB_RAM),)
    # Alpha E handles boot keyboard reports only; standard USB build retains NKRO.
    NKRO_ENABLE = no
endif
ifeq ($(K8_BLUETOOTH_DEBUG),yes)
    ifneq ($(OPENRGB_ENABLE),yes)
        $(error K8 Bluetooth diagnostics currently require the existing OpenRGB RAW HID interface)
    endif
    OPT_DEFS += -DK8_BLUETOOTH_DEBUG
endif

ifneq ($(filter $(K8_BLUETOOTH_STAGE),A2 B1 B1_RAM B2 B2_RAM C1_RAM C3A_RAM C3B_RAM FUNCTIONAL_RAM FUNCTIONAL_RGB_RAM),)
    # Functional RGB production keeps runtime metrics and safety instrumentation
    # without exposing the optional USB Feature diagnostics.
    ifneq ($(K8_BLUETOOTH_STAGE),FUNCTIONAL_RGB_RAM)
        ifneq ($(K8_BLUETOOTH_DEBUG),yes)
            $(error Diagnostic stages require K8_BLUETOOTH_DEBUG=yes)
        endif
    endif
    OPT_DEFS += -DK8_BT_DIAGNOSTICS_V2
    SRC += keyboards/keychron/k8/bluetooth/bt_metrics.c
endif
ifneq ($(filter $(K8_BLUETOOTH_STAGE),B1 B1_RAM),)
    OPT_DEFS += -DK8_BT_RGB_ISOLATION
endif

# Strict Flash-free SPI experiment. Keep legacy B1 unchanged for reproducibility.
ifneq ($(filter $(K8_BLUETOOTH_STAGE),B1_RAM B2_RAM C1_RAM C3A_RAM C3B_RAM FUNCTIONAL_RAM FUNCTIONAL_RGB_RAM),)
    EEPROM_DRIVER = custom
    # Exclude physical programming code even as unused input sections. GNU ld
    # DEFINED assertions below intentionally reject it before/after section GC.
    # This deferred override is restricted to this output and this variant.
    override $(KEYBOARD_OUTPUT)_SRC = $(filter-out %/FLASH/Flash.c,$(PLATFORM_SRC))
    OPT_DEFS += -DK8_BT_RAM_EEPROM
    SRC += keyboards/keychron/k8/bluetooth/bt_eeprom_ram.c
    LDFLAGS += -Wl,--defsym=__k8_forbid_flash_writes=1
endif

ifneq ($(filter $(K8_BLUETOOTH_STAGE),B2_RAM C1_RAM C3A_RAM C3B_RAM FUNCTIONAL_RAM FUNCTIONAL_RGB_RAM),)
    OPT_DEFS += -DK8_BT_RX_CAPTURE -DK8_BT_RGB_RX_COEXIST
    SRC += keyboards/keychron/k8/bluetooth/bt_rx_capture.c keyboards/keychron/k8/bluetooth/bt_rgb_boot.c
    K8_BT_BOOT_RGB ?= static
    ifeq ($(filter $(K8_BT_BOOT_RGB),off static dynamic direct),)
        $(error K8_BT_BOOT_RGB must be off, static, dynamic or direct)
    endif
    ifneq ($(words $(K8_BT_BOOT_RGB)),1)
        $(error K8_BT_BOOT_RGB must be one preset)
    endif
    K8_BT_BOOT_off := 1
    K8_BT_BOOT_static := 2
    K8_BT_BOOT_dynamic := 3
    K8_BT_BOOT_direct := 4
    OPT_DEFS += -DK8_BT_BOOT_RGB=$(K8_BT_BOOT_$(K8_BT_BOOT_RGB))
endif

ifneq ($(filter $(K8_BLUETOOTH_STAGE),C1_RAM C3A_RAM C3B_RAM),)
    OPT_DEFS += -DK8_BT_C1
    CFLAGS += -fstack-usage
endif
ifneq ($(filter $(K8_BLUETOOTH_STAGE),C1_RAM C3A_RAM),)
    ifneq ($(K8_BT_BOOT_RGB),off)
        $(error C1_RAM/C3A_RAM require K8_BT_BOOT_RGB=off)
    endif
endif
ifneq ($(filter $(K8_BLUETOOTH_STAGE),C3A_RAM C3B_RAM),)
    OPT_DEFS += -DK8_BT_C3 -DCRT0_INIT_STACKS=TRUE -DCRT0_STACKS_FILL_PATTERN=0x55555555
    SRC += keyboards/keychron/k8/bluetooth/bt_query.c keyboards/keychron/k8/bluetooth/bt_stack_probe.c
endif
ifeq ($(K8_BLUETOOTH_STAGE),C3B_RAM)
    ifeq ($(K8_BT_C3B_RGB_TX),yes)
        OPT_DEFS += -DK8_BT_C3B_RGB_TX_ENABLED -DK8_BT_RGB_TX_LOAD
        SRC += keyboards/keychron/k8/bluetooth/bt_rgb_load.c
        ifeq ($(K8_BT_BOOT_RGB),off)
            $(error C3B RGB TX requires static/dynamic/direct preset)
        endif
    else ifneq ($(K8_BT_C3B_AUDIT_ONLY),yes)
        $(error C3B_RAM requires explicit K8_BT_C3B_RGB_TX=yes after audit)
    endif
    OPT_DEFS += -DK8_BT_C3B
endif

# First functional pairing/HID build: retain the hardware-tested B1 isolation.
# C3B RGB+TX is still HOLD; no new electrical row state or RGB ISR is enabled.
ifeq ($(K8_BLUETOOTH_STAGE),FUNCTIONAL_RAM)
    ifneq ($(K8_BT_BOOT_RGB),off)
        $(error FUNCTIONAL_RAM requires K8_BT_BOOT_RGB=off while C3B TX is HOLD)
    endif
    OPT_DEFS += -DK8_BT_FUNCTIONAL -DK8_BT_RGB_ISOLATION -DCRT0_INIT_STACKS=TRUE -DCRT0_STACKS_FILL_PATTERN=0x55555555
    SRC += keyboards/keychron/k8/bluetooth/bt_stack_probe.c
    CFLAGS += -fstack-usage
endif

# Functional v0.4: audited I-class RGB/PWM path plus the accepted FIFO TX engine.
ifeq ($(K8_BLUETOOTH_STAGE),FUNCTIONAL_RGB_RAM)
    ifeq ($(K8_BT_BOOT_RGB),off)
        $(error FUNCTIONAL_RGB_RAM requires an enabled RGB boot preset)
    endif
    OPT_DEFS += -DK8_BT_FUNCTIONAL -DK8_BT_FUNCTIONAL_RGB -DCRT0_INIT_STACKS=TRUE -DCRT0_STACKS_FILL_PATTERN=0x55555555
    SRC += keyboards/keychron/k8/bluetooth/bt_stack_probe.c
    CFLAGS += -fstack-usage
endif
