ifeq ($(TARGET_DEVICE),shiba)
$(call symlink-file,,/system_dlkm/lib/modules,$(TARGET_OUT)/lib/modules)
ALL_DEFAULT_INSTALLED_MODULES += $(TARGET_OUT)/lib/modules
endif
