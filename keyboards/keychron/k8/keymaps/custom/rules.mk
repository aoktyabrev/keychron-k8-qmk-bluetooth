# Keychron K8 custom firmware: native Bluetooth, OpenRGB Direct, factory Fn
# controls, Bluetooth status feedback and four Cable-saved RGB profiles.
# Build: make keychron/k8/rgb/ansi:custom   (see docs/BUILD.md)
OPENRGB_ENABLE ?= yes
VIA_ENABLE = no
EXTRAKEY_ENABLE = yes
# Bootmagic Lite has no working SN32 bootloader jump on this board and the
# shared RGB/matrix scan is not running when it would sample Esc.
BOOTMAGIC_ENABLE = no

include keyboards/keychron/k8/bluetooth/rules.mk

# Size-optimized application; selected objects keep O2 below.
override OPT = s

SRC += $(addprefix keyboards/keychron/k8/keymaps/custom/,\
    factory_keys.c runtime_feedback.c \
    profile_storage.c profile_v2.c stock_pg.c stock_pg_sn32.c profile_sealed.c \
    profile_journal.c profile_session.c rgb_profiles.c)
MCU_LDSCRIPT = SN32F240B_profiles
# _usb_reset/_usb_suspend are wrapped to cancel an in-progress profile save.
LDFLAGS += -Wl,--orphan-handling=error,--wrap=_usb_reset,--wrap=_usb_suspend

# Peripheral, RTOS and Flash-session objects keep the O2 code generation that
# was hardware-qualified for page programming. storage_critical_opt.h fails the
# build if one of these objects is ever compiled for size.
K8_STORAGE_O2_FLAGS = -O2 -include keyboards/keychron/k8/keymaps/custom/storage_critical_opt.h
$(foreach r,$(BUILD_DIR)/obj_keychron_k8_rgb_ansi $(BUILD_DIR)/obj_keychron_k8_rgb_ansi_custom,\
    $(eval $(r)/lib/%: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/./lib/%: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/platforms/%: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/drivers/led/sn32/%: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/tmk_core/protocol/chibios/%: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/protocol/chibios/%: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/rgb_matrix_sn32f24xb.o: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/usb_descriptor.o: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/keyboards/keychron/k8/bluetooth/bt_spi_sn32.o: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/keyboards/keychron/k8/keymaps/custom/stock_pg.o: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/keyboards/keychron/k8/keymaps/custom/stock_pg_sn32.o: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS))\
    $(eval $(r)/keyboards/keychron/k8/keymaps/custom/profile_session.o: EXTRAFLAGS += $(K8_STORAGE_O2_FLAGS)))
