# https://beta.docs.qmk.fm/developing-qmk/qmk-reference/getting_started_make_guide#rules-mk-options

# AUTO_SHIFT_ENABLE = yes
# MOUSEKEY_ENABLE = yes
EXTRAKEY_ENABLE = yes    # Audio control and System control

K8_BLUETOOTH_ENABLE ?= no
ifeq ($(K8_BLUETOOTH_ENABLE),yes)
    include keyboards/keychron/k8/bluetooth/rules.mk
else ifneq ($(K8_BLUETOOTH_ENABLE),no)
    $(error K8_BLUETOOTH_ENABLE must be yes or no)
endif
# MAGIC_ENABLE = yes
# MAGIC_KEYCODE_ENABLE = yes

# BOOTMAGIC_ENABLE = no	# https://beta.docs.qmk.fm/using-qmk/hardware-features/feature_bootmagic
# NKRO_ENABLE = no





# Factory controls are opt-in; accepted earlier build flags retain their keymap.
K8_FACTORY_KEYS_ENABLE ?= no
ifeq ($(K8_FACTORY_KEYS_ENABLE),yes)
    ifneq ($(K8_BLUETOOTH_ENABLE),yes)
        $(error K8_FACTORY_KEYS_ENABLE requires K8_BLUETOOTH_ENABLE=yes)
    endif
    ifneq ($(K8_BLUETOOTH_STAGE),FUNCTIONAL_RGB_RAM)
        $(error K8_FACTORY_KEYS_ENABLE requires FUNCTIONAL_RGB_RAM)
    endif
    OPT_DEFS += -DK8_FACTORY_KEYS
    SRC += keyboards/keychron/k8/keymaps/custom/factory_keys.c
else ifneq ($(K8_FACTORY_KEYS_ENABLE),no)
    $(error K8_FACTORY_KEYS_ENABLE must be yes or no)
endif

K8_STATUS_POWER_ENABLE ?= no
ifeq ($(K8_STATUS_POWER_ENABLE),yes)
    ifneq ($(K8_FACTORY_KEYS_ENABLE),yes)
        $(error K8_STATUS_POWER_ENABLE requires K8_FACTORY_KEYS_ENABLE=yes)
    endif
    OPT_DEFS += -DK8_STATUS_POWER
    SRC += keyboards/keychron/k8/keymaps/custom/runtime_feedback.c
else ifneq ($(K8_STATUS_POWER_ENABLE),no)
    $(error K8_STATUS_POWER_ENABLE must be yes or no)
endif

# v0.7 admission step only: no persistence is enabled by this switch.
K8_FLASH_READONLY_PROBE ?= no
ifeq ($(K8_FLASH_READONLY_PROBE),yes)
    ifneq ($(K8_STATUS_POWER_ENABLE),yes)
        $(error K8_FLASH_READONLY_PROBE requires the accepted status/power stage)
    endif
    OPT_DEFS += -DK8_FLASH_READONLY_PROBE
    SRC += keyboards/keychron/k8/keymaps/custom/flash_probe.c
    MCU_LDSCRIPT = SN32F240B_probe
    LDFLAGS += -Wl,--orphan-handling=error
else ifneq ($(K8_FLASH_READONLY_PROBE),no)
    $(error K8_FLASH_READONLY_PROBE must be yes or no)
endif

K8_PROFILE_STORAGE_ENABLE ?= no
ifeq ($(K8_PROFILE_STORAGE_ENABLE),yes)
    ifneq ($(K8_STATUS_POWER_ENABLE),yes)
        $(error Profile storage requires the accepted v0.6 functional flags)
    endif
    ifneq ($(K8_FLASH_READONLY_PROBE),no)
        $(error Profile storage cannot be combined with the old readonly probe)
    endif
    ifneq ($(OPT),s)
        $(error Profile storage requires OPT=s with protected O2 peripheral overrides)
    endif
    OPT_DEFS += -DK8_PROFILE_STORAGE -DK8_STOCK_PG_QUALIFICATION
    SRC += $(addprefix keyboards/keychron/k8/keymaps/custom/,profile_storage.c profile_v2.c stock_pg.c stock_pg_sn32.c profile_sealed.c profile_journal.c profile_session.c rgb_profiles.c)
    MCU_LDSCRIPT = SN32F240B_profiles
    LDFLAGS += -Wl,--orphan-handling=error,--wrap=_usb_reset,--wrap=_usb_suspend
    # Keep accepted O2 code generation for all peripheral/RTOS source files.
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
    LDFLAGS += -Wl,--defsym=__k8_forbid_flash_writes=0,--defsym=__k8_qualified_pg_profiles=1
else ifneq ($(K8_PROFILE_STORAGE_ENABLE),no)
    $(error K8_PROFILE_STORAGE_ENABLE must be yes or no)
endif
