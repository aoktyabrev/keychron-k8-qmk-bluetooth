# Keychron K8 native Bluetooth support for the custom keymap.
# One supported production configuration; K8_BLUETOOTH_DEBUG=yes adds the
# optional USB Feature diagnostics on top of it for development only.
K8_BLUETOOTH_DEBUG ?= no
ifneq ($(filter-out yes no,$(K8_BLUETOOTH_DEBUG)),)
    $(error K8_BLUETOOTH_DEBUG must be yes or no)
endif
ifneq ($(OPENRGB_ENABLE),yes)
    $(error The K8 custom firmware requires OPENRGB_ENABLE=yes)
endif

OPT_DEFS += -DK8_BLUETOOTH_ENABLE
ifeq ($(K8_BLUETOOTH_DEBUG),yes)
    OPT_DEFS += -DK8_BLUETOOTH_DEBUG
endif

# The keyboard-level ../../../ SRC entry escapes BUILD_DIR/obj. Replace it with
# the canonical path while preserving QMK's deferred $(PLATFORM_PATH) entries.
$(eval SRC = $(filter-out ../../../drivers/led/sn32/matrix_sn32f24xx.c,$(value SRC)))
SRC += drivers/led/sn32/matrix_sn32f24xx.c
SRC += $(addprefix keyboards/keychron/k8/bluetooth/,\
    bluetooth.c bt_protocol.c bt_transport.c bt_spi_sn32.c bt_state.c \
    bt_usb.c bt_eeprom_ram.c bt_rgb_boot.c bt_stack_probe.c)
ifeq ($(K8_BLUETOOTH_DEBUG),yes)
    SRC += $(addprefix keyboards/keychron/k8/bluetooth/,bt_debug.c bt_metrics.c bt_rx_capture.c)
endif
EXTRAINCDIRS += keyboards/keychron/k8/bluetooth
USE_CHIBIOS_CONTRIB = yes

# Bluetooth reports are boot-keyboard 6KRO; QMK NKRO is not translated.
NKRO_ENABLE = no
# QMK's blocking USB suspend loop would stop the Bluetooth service; the K8
# task performs USB suspend and remote wakeup itself (bluetooth.c).
OPT_DEFS += -DNO_USB_STARTUP_CHECK

# QMK settings live in SRAM; the vendor Flash writer is excluded from the link.
EEPROM_DRIVER = custom
override $(KEYBOARD_OUTPUT)_SRC = $(filter-out %/FLASH/Flash.c,$(PLATFORM_SRC))

# Stack painting feeds the runtime stack probe that gates SPI TX and Flash saves.
OPT_DEFS += -DCRT0_INIT_STACKS=TRUE -DCRT0_STACKS_FILL_PATTERN=0x55555555
CFLAGS += -fstack-usage
