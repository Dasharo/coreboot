## SPDX-License-Identifier: GPL-2.0-only

# force the shell to bash - the edksetup.sh script doesn't work with dash
export SHELL := env bash

project_name = edk2
export WORKSPACE := $(CURDIR)/workspace

strip_quotes = $(subst ",,$(1))

EDK2_REPOSITORY := $(call strip_quotes,$(CONFIG_EDK2_REPOSITORY))
EDK2_PLATFORMS_REPOSITORY := $(call strip_quotes,$(CONFIG_EDK2_PLATFORMS_REPOSITORY))
EDK2_PATH_REPO_ROOT := $(word 3,$(subst /, ,$(EDK2_REPOSITORY)))
export EDK2_PATH := $(WORKSPACE)/$(EDK2_PATH_REPO_ROOT)

define edk2_abspath
$(if $(filter /%,$(1)),$(1),$(EDK2_PATH)/$(1))
endef

ifeq ($(CONFIG_EDK2_USE_EDK2_PLATFORMS),y)
BUILD_STR += -D USE_EDK2_PLATFORMS=TRUE
export EDK2_PLATFORMS_PATH := $(WORKSPACE)/edk2-platforms
export PACKAGES_PATH := $(EDK2_PATH):\
			$(EDK2_PLATFORMS_PATH)/Platform/Intel:\
			$(EDK2_PLATFORMS_PATH)/Silicon/Intel:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel/Debugging:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel/Network:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel/OutOfBandManagement:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel/PowerManagement:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel/SystemInformation:\
			$(EDK2_PLATFORMS_PATH)/Features/Intel/UserInterface: \
			$(EDK2_PLATFORMS_PATH)/Drivers/
else
export PACKAGES_PATH := $(EDK2_PATH)
endif

OBJCOPY = $(GCC_IA32_PREFIX)objcopy

export GCC_IA32_PREFIX
export GCC_X64_PREFIX
export GCC_ARM_PREFIX
export GCC_AARCH64_PREFIX
# tools_def.txt maps GCC_IA32_PREFIX and GCC_X64_PREFIX both to ENV(GCC_BIN).
# Use the X64 prefix as GCC_BIN since x86_64-elf-gcc handles IA32 (-m32) too.
export GCC_BIN := $(GCC_X64_PREFIX)

# With CONFIG_CCACHE, point GCC_BIN at wrappers that run gcc through ccache.
# Every tool is wrapped (not symlinked) so gcc-ar etc. still see their real
# path. Code generation still happens at LTO link time and is not cached.
ifneq ($(CCACHE),)
CCACHE_WRAP_DIR := $(WORKSPACE)/ccache-bin
GCC_BIN := $(CCACHE_WRAP_DIR)/$(notdir $(GCC_X64_PREFIX))
endif

# With EDK2_GIT_CACHE set to a directory, keep a persistent clone of the
# edk2 repository (with submodules) there and update it before every build.
# The workspace borrows objects from it via git alternates, both when cloned
# and when it already exists, so only objects missing from the cache are
# downloaded. The workspace then depends on the cache staying at the same
# path, see build.sh. Auto gc is disabled in the cache and its submodules, so
# borrowed objects are never pruned. Cache failures are not fatal; waiting
# for the lock times out after 10 minutes.
ifneq ($(EDK2_GIT_CACHE),)
EDK2_CACHE_REPO := $(EDK2_GIT_CACHE)/$(shell printf '%s' '$(EDK2_REPOSITORY)' | sha1sum | cut -c1-12)
EDK2_CLONE_ARGS := --reference-if-able $(EDK2_CACHE_REPO)
define edk2_update_git_cache
	echo "    Updating edk2 git cache $(EDK2_CACHE_REPO)"; \
	mkdir -p $(EDK2_GIT_CACHE) && \
	flock -w 600 $(EDK2_CACHE_REPO).lock sh -ec ' \
		retry() { "$$@" || { sleep 10; "$$@"; } || { sleep 30; "$$@"; }; }; \
		update() ( \
			cd "$$1" && \
			[ -z "$$(find .git -path "*/objects/??/*" ! -name "tmp_*" -empty)" ] && \
			git config gc.auto 0 && \
			git config maintenance.auto false && \
			retry git fetch -q origin && \
			git checkout -q -f --detach $(CONFIG_EDK2_TAG_OR_REV) && \
			git submodule sync -q && \
			retry git submodule update -q --init --checkout && \
			git submodule foreach -q --recursive \
				"git config gc.auto 0 && git config maintenance.auto false" \
		); \
		if [ -d $(EDK2_CACHE_REPO) ] && update $(EDK2_CACHE_REPO); then exit 0; fi; \
		rm -rf $(EDK2_CACHE_REPO).tmp $(EDK2_CACHE_REPO).old; \
		retry git clone -q $(EDK2_REPOSITORY) $(EDK2_CACHE_REPO).tmp; \
		update $(EDK2_CACHE_REPO).tmp; \
		[ ! -d $(EDK2_CACHE_REPO) ] || mv $(EDK2_CACHE_REPO) $(EDK2_CACHE_REPO).old; \
		mv $(EDK2_CACHE_REPO).tmp $(EDK2_CACHE_REPO); \
		rm -rf $(EDK2_CACHE_REPO).old' || \
	echo "    WARNING: edk2 git cache update failed, continuing without it"
endef
# Also covers a workspace cloned before the cache existed. Submodules cloned
# from now on get the matching module repository of the cache as alternate.
define edk2_use_git_cache
	cd $(EDK2_PATH); \
	alt=$(EDK2_CACHE_REPO)/.git/objects; \
	if [ -d $$alt ] && ! grep -qxF $$alt .git/objects/info/alternates 2>/dev/null; then \
		echo $$alt >> .git/objects/info/alternates; \
	fi; \
	git config submodule.alternateLocation superproject; \
	git config submodule.alternateErrorStrategy info
endef
endif

PAYLOAD_NAME=DasharoPayloadPkg

ifeq ($(CONFIG_EDK2_UEFIPAYLOAD),y)
BUILD_STR += -p $(PAYLOAD_NAME)/$(PAYLOAD_NAME).dsc
endif
BUILD_STR += -t GCC
BUILD_STR += -D BOOTLOADER=COREBOOT
BUILD_STR += -D EDK2_WORKSPACE=$(WORKSPACE)
ifneq ($(V),1)
BUILD_STR += -q
ifeq ($(CONFIG_EDK2_UEFIPAYLOAD),y)
BUILD_STR += -s
endif
endif

BUILD_STR += -D BUILD_ARCH=X64

#
# EDK II (edk2/master) has the following build options relevant to coreboot:
#
#
# OPTION			= DEFAULT_VALUE
#
# BOOTSPLASH_IMAGE		= FALSE
ifneq ($(CONFIG_EDK2_BOOTSPLASH_FILE),)
BUILD_STR += -D BOOTSPLASH_IMAGE=TRUE
endif
# BOOT_MANAGER_ESCAPE		= FALSE
ifeq ($(CONFIG_EDK2_BOOT_MANAGER_ESCAPE),y)
BUILD_STR += -D BOOT_MANAGER_ESCAPE=TRUE
endif
# BUILD_TARGETS			= DEBUG
ifeq ($(CONFIG_EDK2_DEBUG),y)
RELEASE_STR = DEBUG
else
RELEASE_STR = RELEASE
endif
# CPU_TIMER_LIB_ENABLE		= TRUE
ifneq ($(CONFIG_EDK2_CPU_TIMER_LIB),y)
BUILD_STR += -D CPU_TIMER_LIB_ENABLE=FALSE
else
BUILD_STR += --pcd gUefiCpuPkgTokenSpaceGuid.PcdCpuCoreCrystalClockFrequency=$(CONFIG_CPU_XTAL_HZ)
endif
# VARIABLE_SUPPORT		= EMU
# MAX_VARIABLE_SIZE		= 0x10000
ifeq ($(CONFIG_SMMSTORE_V2),y)
BUILD_STR += -D VARIABLE_SUPPORT=SMMSTORE
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdMaxVariableSize=0x8000
endif
# PCIE_BASE_ADDRESS		= 0
ifneq ($(CONFIG_ECAM_MMCONF_LENGTH),)
BUILD_STR += --pcd gEfiMdePkgTokenSpaceGuid.PcdPciExpressBaseAddress=$(CONFIG_ECAM_MMCONF_BASE_ADDRESS)
endif
# PCIE_BASE_LENGTH		= 0
ifneq ($(CONFIG_ECAM_MMCONF_LENGTH),)
BUILD_STR += --pcd gEfiMdePkgTokenSpaceGuid.PcdPciExpressBaseSize=$(CONFIG_ECAM_MMCONF_LENGTH)
endif
# PS2_KEYBOARD_ENABLE		= FALSE
ifeq ($(CONFIG_EDK2_PS2_SUPPORT),y)
BUILD_STR += -D PS2_KEYBOARD_ENABLE=TRUE
endif
# PLATFORM_BOOT_TIMEOUT		= 3
ifneq ($(CONFIG_EDK2_BOOT_TIMEOUT),)
BUILD_STR += -D PLATFORM_BOOT_TIMEOUT=$(CONFIG_EDK2_BOOT_TIMEOUT)
endif
# SIO_BUS_ENABLE		= FALSE
ifeq ($(CONFIG_EDK2_PS2_SUPPORT),y)
BUILD_STR += -D SIO_BUS_ENABLE=TRUE
endif
# SHELL_TYPE			= BUILD_SHELL
ifneq ($(CONFIG_EDK2_HAVE_EFI_SHELL),y)
BUILD_STR += -D SHELL_TYPE=NONE
endif
# USE_CBMEM_FOR_CONSOLE		= FALSE
ifeq ($(CONFIG_EDK2_CBMEM_LOGGING),y)
BUILD_STR += -D USE_CBMEM_FOR_CONSOLE=TRUE
endif
# SD_MMC_TIMEOUT		= 1000000
ifneq ($(CONFIG_EDK2_SD_MMC_TIMEOUT),)
BUILD_STR += -D SD_MMC_TIMEOUT=$(shell echo $$(( $(CONFIG_EDK2_SD_MMC_TIMEOUT) * 1000)) )
endif
# EDK2_SECURE_BOOT_SUPPORT      = FALSE
ifeq ($(CONFIG_EDK2_SECURE_BOOT_SUPPORT), y)
BUILD_STR += -D SECURE_BOOT_ENABLE=TRUE
endif
# PCIEXP_SUPPORT_RESIZABLE_BARS = FALSE
#ifeq ($(CONFIG_PCIEXP_SUPPORT_RESIZABLE_BARS), y)
#BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdPcieResizableBarSupport=TRUE
#endif
# Preserve VRT bit in RTC_ADDRESS_REGISTER_D
# AMD SoC sets this every 1.024msec, but the generic code assumes it's read-only and
# hardcoded to 1 like on every Intel chipset since Intel ICH.
ifeq ($(CONFIG_SOC_AMD_COMMON_BLOCK_PSP_GEN2), y)
BUILD_STR += --pcd gPcAtChipsetPkgTokenSpaceGuid.PcdInitialValueRtcRegisterD=0x80
endif
# CAPSULE_SUPPORT		= FALSE
# CAPSULE_MAIN_FW_GUID	=
ifeq ($(CONFIG_DRIVERS_EFI_UPDATE_CAPSULES),y)
BUILD_STR += -D CAPSULE_SUPPORT=TRUE
BUILD_STR += -D CAPSULE_MAIN_FW_GUID=$(CONFIG_DRIVERS_EFI_MAIN_FW_GUID)
BUILD_STR += -D CAPSULE_EC_FW_GUID=$(CONFIG_DRIVERS_EFI_EC_FW_GUID)
ifneq ($(CONFIG_EC_DASHARO_EC_FLASH_SIZE),)
BUILD_STR += --pcd gDasharoPayloadPkgTokenSpaceGuid.PcdEcFlashSize=$(CONFIG_EC_DASHARO_EC_FLASH_SIZE)
endif
# Keep the SMBIOS serial number and UUID in RO_VPD instead of CBFS files
ifneq ($(CONFIG_SMBIOS_SERIAL_FROM_VPD)$(CONFIG_SMBIOS_UUID_FROM_VPD),)
BUILD_STR += --pcd gDasharoPayloadPkgTokenSpaceGuid.PcdSmbiosDataInVpd=TRUE
endif
ifeq ($(CONFIG_EDK2_CAPSULE_DOES_NOT_SURVIVE_RESET),y)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSupportUpdateCapsuleReset=FALSE
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdCapsuleOnDiskSupport=TRUE
# Ensure the maximum capsule size on disk is big enough to hold whole image
# Currently we give a safe value of 1.5 x CONFIG_ROM_SZE
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdMaxSizeNonPopulateCapsule=$(CONFIG_EDK2_CAPSULE_ON_DISK_SIZE)
endif
ifeq ($(CONFIG_EDK2_CAPSULES_V2),y)
BUILD_STR += -D CAPSULES_V2=TRUE
# Ensure the maximum capsule size on disk is big enough to hold whole image
# Currently we give a safe value of 1.5 x CONFIG_ROM_SZE
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdMaxSizeNonPopulateCapsule=$(CONFIG_EDK2_CAPSULE_ON_DISK_SIZE)
endif
endif
# QEMU_PLATFORM			= FALSE
ifneq ($(CONFIG_QEMU_PLATFORM),)
BUILD_STR += -D QEMU_PLATFORM=TRUE
endif
ifeq ($(CONFIG_DRIVERS_EFI_CAPSULE_ACCEPT_EMBEDDED_DRIVERS),y)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdCapsuleEmbeddedDriverSupport=TRUE
endif
ifeq ($(CONFIG_DRIVERS_EFI_CAPSULE_EMBED_FMP_DXE),y)
BUILD_STR += -D CAPSULE_EMBED_FMP_DXE=TRUE
endif

CAPSULE_PCD_INC_REL := BaseTools/Source/Python/Pkcs7Sign/TestRoot.cer.gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr.inc
CAPSULE_PCD_INC := $(EDK2_PATH)/$(CAPSULE_PCD_INC_REL)
CAPSULE_PCD_NAME := gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr

CAPSULE_GUID := $(call strip_quotes,$(CONFIG_DRIVERS_EFI_MAIN_FW_GUID))
CAPSULE_REGIONS := $(call strip_quotes,$(CONFIG_DRIVERS_EFI_CAPSULE_REGIONS))
CAPSULE_LOCALVERSION := $(call strip_quotes,$(CONFIG_LOCALVERSION))
CAPSULE_SIGNER_PRIVATE_CERT := $(call strip_quotes,$(CONFIG_DRIVERS_EFI_CAPSULE_SIGNER_PRIVATE_CERT))
CAPSULE_OTHER_PUBLIC_CERT := $(call strip_quotes,$(CONFIG_DRIVERS_EFI_CAPSULE_OTHER_PUBLIC_CERT))
CAPSULE_TRUSTED_PUBLIC_CERT := $(call strip_quotes,$(CONFIG_DRIVERS_EFI_CAPSULE_TRUSTED_PUBLIC_CERT))

CAPSULE_SIGNER_PRIVATE_CERT_PATH := $(call edk2_abspath,$(CAPSULE_SIGNER_PRIVATE_CERT))
CAPSULE_OTHER_PUBLIC_CERT_PATH := $(call edk2_abspath,$(CAPSULE_OTHER_PUBLIC_CERT))
CAPSULE_TRUSTED_PUBLIC_CERT_PATH := $(call edk2_abspath,$(CAPSULE_TRUSTED_PUBLIC_CERT))

# TODO @starlabs: Depends on unmerged EDK2 patches.
# AppendRmapManifest.py moved from BaseTools/Scripts to UefiPayloadPkg/Tools in
# newer edk2 trees.
EDK2_APPEND_RMAP_MANIFEST = $(firstword $(wildcard \
	$(EDK2_PATH)/$(PAYLOAD_NAME)/Tools/AppendRmapManifest.py \
	$(EDK2_PATH)/UefiPayloadPkg/Tools/AppendRmapManifest.py \
	$(EDK2_PATH)/BaseTools/Scripts/AppendRmapManifest.py \
))

# If FmpDxe is built, edk2 also places it in the top-level X64 output dir.
EDK2_FMP_DXE = $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_GCC/X64/FmpDxe.efi

CAPSULE_ROOT_CERT_DER := $(WORKSPACE)/capsule_trusted_root.der

#
# One or more downstream edk2 repositories support the following additional options:
#
ifeq ($(CONFIG_EDK2_REPO_OFFICIAL),)

# FOLLOW_BGRT_SPEC		= FALSE
ifeq ($(CONFIG_EDK2_FOLLOW_BGRT_SPEC),y)
BUILD_STR += -D FOLLOW_BGRT_SPEC=TRUE
endif
# GOP_DRIVER			= FALSE
ifeq ($(CONFIG_EDK2_GOP_DRIVER), y)
BUILD_STR += -D USE_PLATFORM_GOP=TRUE
# USE_LAPTOP_LID_LIB		= FALSE
ifeq ($(CONFIG_EDK2_USE_LAPTOP_LID_LIB), y)
BUILD_STR += -D USE_LAPTOP_LID_LIB=TRUE
endif
endif
# PRIORITIZE_INTERNAL		= FALSE
ifeq ($(CONFIG_EDK2_PRIORITIZE_INTERNAL),y)
BUILD_STR += -D PRIORITIZE_INTERNAL=TRUE
endif
# TPM_ENABLE			= TRUE
ifeq ($(CONFIG_EDK2_DISABLE_TPM),y)
BUILD_STR += -D TPM_ENABLE=FALSE
endif
# TIMER_SUPPORT			= HPET
ifeq ($(CONFIG_EDK2_USE_LAPIC_TIMER),y)
BUILD_STR += -D TIMER_SUPPORT=LAPIC
endif
# LOAD_OPTION_ROMS		= FALSE
ifeq ($(CONFIG_EDK2_LOAD_OPTION_ROMS),y)
BUILD_STR += -D LOAD_OPTION_ROMS=TRUE
endif

#
# The Dasharo repository has the following additional options:
#
ifneq ($(CONFIG_EDK2_DISABLE_TPM),y)
ifeq ($(CONFIG_EDK2_USE_UEFIVAR_BACKED_TPM_PPI),y)
BUILD_STR += -D USE_UEFIVAR_BACKED_TPM_PPI=TRUE
endif
endif
# ABOVE_4G_MEMORY		= TRUE
ifneq ($(CONFIG_EDK2_ABOVE_4G_MEMORY),y)
BUILD_STR += -D ABOVE_4G_MEMORY=FALSE
endif
# SERIAL_TERMINAL	= FALSE
ifeq ($(CONFIG_EDK2_SERIAL_SUPPORT),y)
BUILD_STR += -D DISABLE_SERIAL_TERMINAL=FALSE
BUILD_STR += -D SERIAL_TERMINAL=TRUE
# PcdSerialRedirectionDefaultState	= FALSE
ifeq ($(CONFIG_EDK2_DASHARO_SERIAL_REDIRECTION_DEFAULT_ENABLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSerialRedirectionDefaultState=TRUE
endif
ifeq ($(CONFIG_EDK2_HAVE_2ND_UART),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdHave2ndUart=TRUE
ifeq ($(CONFIG_EDK2_DASHARO_SERIAL_REDIRECTION2_DEFAULT_ENABLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSerialRedirection2DefaultState=TRUE
endif
endif # CONFIG_EDK2_HAVE_2ND_UART
# PcdSerialPortToggleEnabled = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_SERIAL_PORT_TOGGLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSerialPortToggleEnabled=TRUE
endif
endif # SERIAL_TERMINAL
# PS2_KEYBOARD_ENABLE           = FALSE
ifeq ($(CONFIG_EDK2_PS2_SUPPORT),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowPs2Option=TRUE
# SKIP_PS2_DETECT               = FALSE
ifeq ($(CONFIG_EDK2_SKIP_PS2_DETECT),y)
BUILD_STR += --pcd g$(PAYLOAD_NAME)TokenSpaceGuid.PcdSkipPs2Detect=TRUE
endif # SKIP_PS2_DETECT
else
BUILD_STR += --pcd g$(PAYLOAD_NAME)TokenSpaceGuid.PcdSkipPs2Detect=TRUE
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowPs2Option=FALSE
endif # PS2_KEYBOARD_ENABLE
# SYSTEM76_EC_LOGGING		= FALSE
ifeq ($(CONFIG_EDK2_SYSTEM76_EC_LOGGING),y)
BUILD_STR += -D SYSTEM76_EC_LOGGING=TRUE
endif
# NETWORK_IPXE                  = FALSE
ifeq ($(CONFIG_EDK2_IPXE),y)
BUILD_STR += -D NETWORK_IPXE=TRUE
BUILD_STR += --pcd g$(PAYLOAD_NAME)TokenSpaceGuid.PcdiPXEOptionName=L"$(CONFIG_EDK2_IPXE_OPTION_NAME)"
endif
# SECURE_BOOT_DEFAULT_ENABLE    = TRUE
ifneq ($(CONFIG_EDK2_SECURE_BOOT_DEFAULT_ENABLE),y)
BUILD_STR += -D SECURE_BOOT_DEFAULT_ENABLE=FALSE
endif
# SATA_PASSWORD_ENABLE          = TRUE
ifeq ($(CONFIG_EDK2_SATA_PASSWORD),y)
BUILD_STR += -D SATA_PASSWORD_ENABLE=TRUE
endif
# OPAL_PASSWORD_ENABLE          = TRUE
ifeq ($(CONFIG_EDK2_OPAL_PASSWORD),y)
BUILD_STR += -D OPAL_PASSWORD_ENABLE=TRUE
endif
# SETUP_PASSWORD_ENABLE         = FALSE
ifeq ($(CONFIG_EDK2_SETUP_PASSWORD),y)
BUILD_STR += -D SETUP_PASSWORD_ENABLE=TRUE
endif
# NETWORK_LAN_ROM               = FALSE
ifneq ($(CONFIG_EDK2_LAN_ROM_DRIVER),)
BUILD_STR += -D NETWORK_LAN_ROM=TRUE
endif
# DISABLE_MTRR_PROGRAMMING      = TRUE
ifneq ($(CONFIG_EDK2_DISABLE_MTRR_PROGRAMMING),y)
BUILD_STR += -D DISABLE_MTRR_PROGRAMMING=FALSE
endif
# IOMMU_ENABLE                  = FALSE
ifeq ($(CONFIG_IOMMU_ENABLE),y)
BUILD_STR += -D IOMMU_ENABLE=TRUE
# PcdIommuDefaultState          = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_IOMMU_DEFAULT_ENABLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdIommuDefaultState=TRUE
endif
endif
# DASHARO_SYSTEM_FEATURES       = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_SYSTEM_FEATURES),y)
BUILD_STR += -D DASHARO_SYSTEM_FEATURES_ENABLE=TRUE
endif
# DASHARO_SECURITY_OPTIONS      = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_SECURITY_OPTIONS),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowSecurityMenu=TRUE
endif
# DASHARO_INTEL_ME_OPTIONS      = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_INTEL_ME_OPTIONS),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowIntelMeMenu=TRUE
endif
# DASHARO_NETWORK_CONFIG        = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_NETWORK_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowNetworkMenu=TRUE
endif
# DASHARO_USB_CONFIG            = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_USB_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowUsbMenu=TRUE
# USB_MENU_SHOW_USB_STACK_OPTION = TRUE
ifneq ($(CONFIG_EDK2_DASHARO_USB_STACK_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdUsbMenuShowUsbStackOption=FALSE
endif
endif
# DASHARO_CHIPSET_CONFIG        = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_CHIPSET_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowChipsetMenu=TRUE
endif
# Always set the default power failure state to some value
ifeq ($(CONFIG_HAVE_POWER_STATE_AFTER_FAILURE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdDefaultPowerFailureState=$(CONFIG_MAINBOARD_POWER_FAILURE_STATE)
else
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdDefaultPowerFailureState=0
endif
# DASHARO_POWER_CONFIG          = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_POWER_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowPowerMenu=TRUE

ifneq ($(CONFIG_EDK2_SLEEP_TYPE_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowSleepType=FALSE
endif # CONFIG_EDK2_SLEEP_TYPE_OPTION

ifeq ($(CONFIG_EDK2_FAN_CURVE_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowFanCurve=TRUE
ifeq ($(CONFIG_EDK2_FAN_OFF_CURVE_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowFanCurveOffOption=TRUE
endif # CONFIG_EDK2_FAN_OFF_CURVE_OPTION
ifeq ($(CONFIG_EDK2_CUSTOM_FAN_CURVE_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuCustomFanCurve=TRUE
endif # CONFIG_EDK2_CUSTOM_FAN_CURVE_OPTION
endif # CONFIG_EDK2_FAN_CURVE_OPTION

ifeq ($(CONFIG_EDK2_BATTERY_CONFIG_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowBatteryThresholds=TRUE
endif

ifeq ($(CONFIG_EDK2_USB_PORT_POWER_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowUsbPowerOption=TRUE
endif

ifeq ($(CONFIG_EDK2_BATTERY_BOOST_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowBatteryBoostOption=TRUE
endif

ifeq ($(CONFIG_EDK2_DGPU_POWER_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowDGPUPowerOption=TRUE
endif

ifeq ($(CONFIG_EDK2_RENDER_STANDBY_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPowerMenuShowRenderStandbyOption=TRUE
endif

endif # CONFIG_EDK2_DASHARO_POWER_CONFIG
# DASHARO_PCI_CONFIG            = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_PCI_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowPciMenu=TRUE
endif
# PcdShowMemoryMenu = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_MEMORY_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowMemoryMenu=TRUE
ifeq ($(CONFIG_EDK2_DASHARO_SPD_PROFILE_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowMemorySpdProfileOption=TRUE
endif
ifeq ($(CONFIG_EDK2_DASHARO_IBECC_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowMemoryIbeccOption=TRUE
endif
endif # PcdShowMemoryMenu
# DASHARO_NETWORK_BOOT_DEFAULT_ENABLE   = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_NETWORK_BOOT_DEFAULT_ENABLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdDefaultNetworkBootEnable=TRUE
endif
ifeq ($(CONFIG_EDK2_DASHARO_OC_WDT_ENABLE_DEFAULT),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdOcWdtEnableDefault=TRUE
endif
ifeq ($(CONFIG_EDK2_DASHARO_OC_WDT_SHOW),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowOcWdtOptions=TRUE
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdOcWdtTimeoutDefault=$(CONFIG_SOC_INTEL_COMMON_OC_WDT_TIMEOUT_SECONDS)
endif
# PCIEXP_SUPPORT_RESIZABLE_BARS = FALSE
ifeq ($(CONFIG_PCIEXP_SUPPORT_RESIZABLE_BARS),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPciMenuShowResizeableBars=TRUE
endif
# PcdPciMenuShowBifurcation     = FALSE
ifeq ($(CONFIG_EDK2_PCIE_BIFURCATION_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdPciMenuShowBifurcation=TRUE
endif
# BATTERY_CHECK                 = FALSE
ifeq ($(CONFIG_EDK2_ENABLE_BATTERY_CHECK),y)
BUILD_STR += -D BATTERY_CHECK=TRUE
endif
# LOAD_OPTION_ROMS              = TRUE
ifeq ($(CONFIG_EDK2_DISABLE_OPTION_ROMS),y)
BUILD_STR += -D LOAD_OPTION_ROMS=FALSE
endif
# PRINT_SOL_STRINGS             = FALSE
ifeq ($(CONFIG_EDK2_PRINT_SOL_STRINGS),y)
BUILD_STR += --pcd g$(PAYLOAD_NAME)TokenSpaceGuid.PcdPrintSolStrings=TRUE
endif
# CREATE_PREINSTALLED_BOOT_OPTIONS = FALSE
ifeq ($(CONFIG_EDK2_CREATE_PREINSTALLED_BOOT_OPTIONS),y)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdCreatePreInstalledBootOptions=TRUE
endif
# SHOW_CAMERA_OPTION = FALSE
ifeq ($(CONFIG_EDK2_SHOW_CAMERA_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSecurityShowCameraOption=TRUE
endif
# SHOW_WIFI_BT_OPTION = FALSE
ifeq ($(CONFIG_EDK2_SHOW_WIFI_BT_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSecurityShowWiFiBtOption=TRUE
endif
# PERFORMANCE_MEASUREMENT_ENABLE = FALSE
ifeq ($(CONFIG_EDK2_PERFORMANCE_MEASUREMENT_ENABLE),y)
BUILD_STR += -D PERFORMANCE_MEASUREMENT_ENABLE=TRUE
endif
ifneq ($(CONFIG_HAVE_INTEL_ME_HAP),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdIntelMeHapAvailable=FALSE
endif
ifneq ($(CONFIG_INTEL_ME_DEFAULT_STATE),)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdIntelMeDefaultState=$(CONFIG_INTEL_ME_DEFAULT_STATE)
endif
ifeq ($(CONFIG_EDK2_DGPU_POWER_OPTION),y)
ifneq ($(CONFIG_DGPU_ONLY_AVAILABLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdDgpuOnlyAvailable=FALSE
endif
endif
# IPMI_ENABLE                   = FALSE
ifeq ($(CONFIG_EDK2_IPMI),y)
BUILD_STR += -D IPMI_ENABLE=TRUE
BUILD_STR += -D IPMI_KCS_BASE=$(CONFIG_BMC_KCS_BASE)
endif
# GIGABYTE_BMC_SYSINFO_ENABLE   = FALSE
ifeq ($(CONFIG_EDK2_GIGABYTE_BMC_SYSINFO),y)
BUILD_STR += -D GIGABYTE_BMC_SYSINFO_ENABLE=TRUE
endif
# RAM_DISK_ENABLE               = FALSE
ifeq ($(CONFIG_EDK2_RAM_DISK_ENABLE),y)
BUILD_STR += -D RAM_DISK_ENABLE=TRUE
endif
# APU_CONFIG_ENABLE             = FALSE
ifeq ($(CONFIG_VENDOR_PCENGINES),y)
BUILD_STR += -D APU_CONFIG_ENABLE=TRUE
endif

BUILD_STR += -D BOOT_MENU_KEY=$(CONFIG_EDK2_BOOT_MENU_KEY)
BUILD_STR += -D SETUP_MENU_KEY=$(CONFIG_EDK2_SETUP_MENU_KEY)

# PcdShowLockBios               = FALSE
ifneq ($(CONFIG_EDK2_DISABLE_BIOS_LOCK),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowLockBios=TRUE
endif
# PcdShowSmmBwp                 = FALSE
ifeq ($(CONFIG_EDK2_ENABLE_SMM_BWP),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowSmmBwp=TRUE
# PcdSmmBwpDefaultState         = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_SMM_BWP_DEFAULT_ENABLE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSmmBwpDefaultState=TRUE
endif
endif
# PcdSleepTypeDefaultS3         = FALSE
ifeq ($(CONFIG_EDK2_S3_SLEEP_DEFAULT),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdSleepTypeDefaultS3=TRUE
endif
# PcdShowFum                    = TRUE
ifneq ($(CONFIG_EDK2_ENABLE_FUM),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowFum=FALSE
endif
# UART_ON_SUPERIO               = FALSE
ifeq ($(CONFIG_EDK2_SERIAL_ON_SUPERIO),y)
BUILD_STR += -D UART_ON_SUPERIO=TRUE
endif
# FTDI_USB_UART_SUPPORT         = FALSE
ifeq ($(CONFIG_EDK2_FTDI_USB_UART_SUPPORT),y)
BUILD_STR += -D FTDI_USB_UART_SUPPORT=TRUE
endif
# PcdShowCpuMenu = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_CPU_CONFIG),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowCpuMenu=TRUE
endif
# PcdShowCpuCoreDisable = FALSE
ifeq ($(CONFIG_EDK2_CORE_DISABLE_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowCpuCoreDisable=TRUE
endif
# PcdShowCpuHyperThreading = FALSE
ifeq ($(CONFIG_EDK2_HYPERTHREADING_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowCpuHyperThreading=TRUE
endif
# PcdCpuHyperThreadingDefault = TRUE
ifneq ($(CONFIG_EDK2_HYPERTHREADING_DEFAULT_STATE),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdCpuHyperThreadingDefault=FALSE
endif
# PcdShowCpuThrottlingThreshold = FALSE
ifeq ($(CONFIG_EDK2_CPU_THROTTLING_THRESHOLD_OPTION),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowCpuThrottlingThreshold=TRUE
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdCpuThrottlingOffsetDefault=$(CONFIG_EDK2_CPU_THROTTLING_THRESHOLD_DEFAULT)
# PcdCpuMaxTemperature = 100
ifneq ($(CONFIG_CPU_MAX_TEMPERATURE),)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdCpuMaxTemperature=$(CONFIG_CPU_MAX_TEMPERATURE)
endif
endif
# PcdFastBootFeatureEnabled = FALSE
ifeq ($(CONFIG_EDK2_ENABLE_FAST_BOOT_FEATURE),y)
BUILD_STR += --pcd gEfiMdePkgTokenSpaceGuid.PcdFastBootFeatureEnabled=TRUE
endif
# PcdQuietBootFeatureEnabled = FALSE
ifeq ($(CONFIG_EDK2_ENABLE_QUIET_BOOT_FEATURE),y)
BUILD_STR += --pcd gEfiMdePkgTokenSpaceGuid.PcdQuietBootFeatureEnabled=TRUE
endif
# PcdIntelMeMenuShowCbntStatus = FALSE
ifeq ($(CONFIG_EDK2_DASHARO_INTEL_ME_CBNT_STATUS),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdIntelMeMenuShowCbntStatus=TRUE
endif
# PcdFumAutoIpxeBoot = TRUE
ifneq ($(CONFIG_EDK2_FUM_AUTO_IPXE_BOOT),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdFumAutoIpxeBoot=FALSE
endif
# USE_AMD_PLATFORM_GOP = FALSE
ifeq ($(CONFIG_EDK2_AMD_GOP_DRIVER),y)
BUILD_STR += -D USE_AMD_PLATFORM_GOP=TRUE
BUILD_STR += --pcd gDasharoPayloadPkgTokenSpaceGuid.AmdVbiosOptionRomVendorId=$(CONFIG_EDK2_VGA_BIOS_VENDOR_ID)
BUILD_STR += --pcd gDasharoPayloadPkgTokenSpaceGuid.AmdVbiosOptionRomDeviceId=$(CONFIG_EDK2_VGA_BIOS_DEVICE_ID)
endif
# PcdShowSecurityStmOption = FALSE
ifeq ($(CONFIG_STM),y)
BUILD_STR += --pcd gDasharoSystemFeaturesTokenSpaceGuid.PcdShowSecurityStmOption=TRUE
endif

BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareVersionString=$(CONFIG_EDK2_FW_VERSION)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareVendor=$(CONFIG_EDK2_FW_VENDOR)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareReleaseDateString=$(CONFIG_EDK2_FW_RELEASE_DATE)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareRevision=$(CONFIG_EDK2_FW_REVISION)

endif # !CONFIG_EDK2_REPO_OFFICIAL

#
# EDKII has the below PCDs that are relevant to coreboot:
#
# Allows EDKII to use the full framebuffer
ifeq ($(CONFIG_EDK2_FULL_SCREEN_SETUP),y)
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdConOutRow=0
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdConOutColumn=0
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSetupConOutRow=0
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSetupConOutColumn=0
else
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdConOutRow=40
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdConOutColumn=128
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSetupConOutRow=40
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSetupConOutColumn=128
endif

BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdAcpiDefaultOemId="COREv4"
BUILD_STR += --pcd gUefiCpuPkgTokenSpaceGuid.PcdFirstTimeWakeUpAPsBySipi=FALSE

BUILD_STR += --pcd gUefiCpuPkgTokenSpaceGuid.PcdCpuApInitTimeOutInMicroSeconds=$(CONFIG_EDK2_AP_INIT_TIMEOUT)
BUILD_STR += -D MAX_LOGICAL_PROCESSORS=$(CONFIG_EDK2_MAX_CPUS)

# coreboot produces SMBIOS 3.0.0 tables
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSmbiosVersion=0x0308
BUILD_STR += --pcd gEfiMdeModulePkgTokenSpaceGuid.PcdSmbiosDocRev=0x0

bootloader = $(word 8,$(subst /, ,$(BUILD_STR)))

ifneq ($(CONFIG_EDK2_CUSTOM_BUILD_PARAMS),)
BUILD_STR += $(CONFIG_EDK2_CUSTOM_BUILD_PARAMS)
endif

all: $(PAYLOAD_NAME)

$(WORKSPACE):
	mkdir $(WORKSPACE)

$(EDK2_PLATFORMS_PATH): $(WORKSPACE)
	if [ ! -d "$(EDK2_PLATFORMS_PATH)" ]; then \
		git clone --recurse-submodules $(CONFIG_EDK2_PLATFORMS_REPOSITORY) $(EDK2_PLATFORMS_PATH) -j5; \
	fi
	cd $(EDK2_PLATFORMS_PATH); \
		if ! git rev-parse --verify -q $(CONFIG_EDK2_PLATFORMS_TAG_OR_REV)^{object} >/dev/null; then \
			echo "    $(CONFIG_EDK2_PLATFORMS_TAG_OR_REV) is not a valid git reference"; \
			exit 1; \
		fi; \
		if git status --ignore-submodules=dirty | grep -q "nothing to commit, working tree clean"; then \
			echo "    Checking out edk2-platforms revision $(CONFIG_EDK2_PLATFORMS_TAG_OR_REV)"; \
			git checkout --detach $(CONFIG_EDK2_PLATFORMS_TAG_OR_REV) -f; \
		else \
			echo "    Working directory not clean; will not overwrite"; \
		fi; \
		git submodule update --init --checkout

$(EDK2_PATH): $(WORKSPACE)
	$(edk2_update_git_cache)
	if [ ! -d "$(EDK2_PATH)" ]; then \
		git clone $(EDK2_CLONE_ARGS) $(CONFIG_EDK2_REPOSITORY) $(EDK2_PATH) -j5; \
	fi
	$(edk2_use_git_cache)
	for f in $$(find $(EDK2_PATH)/.git -path '*/objects/info/alternates'); do \
		while read -r alt; do \
			if [ ! -d "$$alt" ]; then \
				echo "ERROR: edk2 workspace borrows git objects from $$alt, which is missing."; \
				echo "Set EDK2_GIT_CACHE to that cache again or remove $(WORKSPACE). See build.sh."; \
				exit 1; \
			fi; \
		done < "$$f"; \
	done
	cd $(EDK2_PATH); \
		git checkout -- MdeModulePkg/Logo/Logo.bmp > /dev/null 2>&1 || true; \
		git checkout "$(CAPSULE_PCD_INC_REL)" > /dev/null 2>&1 || true; \
		if ! git ls-files --error-unmatch "$(CAPSULE_PCD_INC_REL)" >/dev/null 2>&1; then \
			rm -f "$(CAPSULE_PCD_INC_REL)" || true; \
		fi; \
		if [ "$(CONFIG_EDK2_CAPSULES_V2)" = y ]; then \
			git checkout -- DasharoPayloadPkg/CapsuleSplashDxe/Logo.bmp > /dev/null 2>&1 || true; \
		fi; \
		if [ -e $(PAYLOAD_NAME)/ShimLayer/UniversalPayload.o ]; then \
			rm $(PAYLOAD_NAME)/ShimLayer/UniversalPayload.o; \
		fi; \
		echo "    Fetching new commits from $(CONFIG_EDK2_REPOSITORY)"; \
		git fetch origin 2>/dev/null; \
		if ! git rev-parse --verify -q $(CONFIG_EDK2_TAG_OR_REV)^{object} >/dev/null; then \
			echo "    $(CONFIG_EDK2_TAG_OR_REV) is not a valid git reference"; \
			exit 1; \
		fi; \
		if git status --ignore-submodules=dirty | grep -q -e clean -e "nothing added"; then \
			echo "    Checking out $(project_name) revision $(CONFIG_EDK2_TAG_OR_REV)"; \
			git checkout --detach $(CONFIG_EDK2_TAG_OR_REV) -f; \
			git submodule update --checkout --recursive; \
		else \
			echo "    Working directory not clean; will not overwrite"; \
		fi; \
		git submodule update --init --checkout

logo: $(EDK2_PATH)
	case "$(CONFIG_EDK2_BOOTSPLASH_FILE)" in \
		"") ;; \
		/*) convert -background None $(CONFIG_EDK2_BOOTSPLASH_FILE) \
			BMP3:$(EDK2_PATH)/MdeModulePkg/Logo/Logo.bmp;; \
		*) convert -background None $(top)/$(CONFIG_EDK2_BOOTSPLASH_FILE) \
			BMP3:$(EDK2_PATH)/MdeModulePkg/Logo/Logo.bmp;; \
	esac; \
	if [ "$(CONFIG_EDK2_CAPSULES_V2)" = y ]; then \
		case "$(CONFIG_BOOTSPLASH_REGION_LOGO_FILE)" in \
			"") cp $(EDK2_PATH)/MdeModulePkg/Logo/Logo.bmp \
				$(EDK2_PATH)/DasharoPayloadPkg/CapsuleSplashDxe/Logo.bmp;; \
			/*) magick -background None $(CONFIG_BOOTSPLASH_REGION_LOGO_FILE) \
				BMP3:$(EDK2_PATH)/DasharoPayloadPkg/CapsuleSplashDxe/Logo.bmp;; \
			*) magick -background None $(top)/$(CONFIG_BOOTSPLASH_REGION_LOGO_FILE) \
				BMP3:$(EDK2_PATH)/DasharoPayloadPkg/CapsuleSplashDxe/Logo.bmp;; \
		esac \
	fi

gop_driver: $(EDK2_PATH)
	if [ -n "$(CONFIG_EDK2_GOP_DRIVER)" ]; then \
		echo "Using GOP driver $(CONFIG_EDK2_GOP_FILE)"; \
		cp $(top)/$(CONFIG_EDK2_GOP_FILE) $(EDK2_PATH)/$(PAYLOAD_NAME)/IntelGopDriver.efi; \
		cp $(top)/$(CONFIG_INTEL_GMA_VBT_FILE) $(EDK2_PATH)/$(PAYLOAD_NAME)/vbt.bin; \
	fi; \
	if [ -n "$(CONFIG_EDK2_AMD_GOP_DRIVER)" ]; then \
		echo "Using GOP driver $(CONFIG_EDK2_GOP_FILE)"; \
		cp $(top)/$(CONFIG_EDK2_GOP_FILE) $(EDK2_PATH)/$(PAYLOAD_NAME)/AmdGopDriver.efi; \
		cp $(top)/$(CONFIG_VGA_BIOS_FILE) $(EDK2_PATH)/$(PAYLOAD_NAME)/Vbios.bin; \
	fi; \

lan_rom: $(EDK2_PATH)
	case "$(CONFIG_EDK2_LAN_ROM_DRIVER)" in \
		"") ;; \
		/*) mkdir -p $(EDK2_PATH)/$(PAYLOAD_NAME)/NetworkDrivers/; \
		    cp $(CONFIG_EDK2_LAN_ROM_DRIVER) \
				$(EDK2_PATH)/$(PAYLOAD_NAME)/NetworkDrivers/LanRom.efi;; \
		*) mkdir -p $(EDK2_PATH)/$(PAYLOAD_NAME)/NetworkDrivers/; \
		   cp $(top)/$(CONFIG_EDK2_LAN_ROM_DRIVER) \
				$(EDK2_PATH)/$(PAYLOAD_NAME)/NetworkDrivers/LanRom.efi;; \
	esac \

ipxe_rom: $(EDK2_PATH)
	if [ "$(CONFIG_EDK2_IPXE)" == "y" ]; then \
		echo "    Including externally built iPXE"; \
		mkdir -p $(EDK2_PATH)/$(PAYLOAD_NAME)/NetworkDrivers/; \
		cp $(top)/payloads/external/iPXE/ipxe/ipxe.rom \
			$(EDK2_PATH)/$(PAYLOAD_NAME)/NetworkDrivers/ipxe.efi; \
	fi \

checktools:
	echo -n "EDK2: Checking uuid-dev:"
	echo "#include <uuid/uuid.h>" > libtest.c
	echo "int main(int argc, char **argv) { (void) argc; (void) argv; return 0; }" >> libtest.c
	$(HOSTCC) $(HOSTCCFLAGS) libtest.c -o libtest >/dev/null 2>&1 && echo "    Found!" || \
		( echo "    Not found!"; \
			echo "ERROR: please_install uuid-dev (libuuid-devel)"; exit 1 )
	rm -rf libtest.c libtest
	echo -n "EDK2: Checking nasm:"
	type nasm > /dev/null 2>&1 && echo "        Found!" || \
		( echo "        Not found!"; echo "ERROR: Please install nasm."; exit 1 )
	echo -n "EDK2: Checking imagemagick:"
	-convert -size 1x1 xc: test.png &> /dev/null;
	if [ -f test.png ]; then \
		rm test.png && echo " Found!"; \
	else \
		echo " Not found!"; \
		echo "ERROR: Please install imagemagick"; \
		exit 1; \
	fi

ifeq ($(CONFIG_DRIVERS_EFI_UPDATE_CAPSULES)$(CONFIG_DRIVERS_EFI_GENERATE_CAPSULE),yy)
capsule_keys: $(EDK2_PATH)
	type openssl > /dev/null 2>&1 || ( echo "ERROR: Please install openssl."; exit 1 )
	test -f "$(CAPSULE_TRUSTED_PUBLIC_CERT_PATH)"
	test -f "$(EDK2_PATH)/BaseTools/Scripts/BinToPcd.py"
	mkdir -p "$(dir $(CAPSULE_PCD_INC))"
	openssl x509 -in "$(CAPSULE_TRUSTED_PUBLIC_CERT_PATH)" -outform der -out "$(CAPSULE_ROOT_CERT_DER)"
	python3 "$(EDK2_PATH)/BaseTools/Scripts/BinToPcd.py" -q -x \
		-i "$(CAPSULE_ROOT_CERT_DER)" -o "$(CAPSULE_PCD_INC)" -p "$(CAPSULE_PCD_NAME)"

prep: capsule_keys
endif

print:
	echo "   ##### $(project_name) Build Summary #####"
	echo "   Repository:     $(CONFIG_EDK2_REPOSITORY)"
	echo "   Branch:         $(CONFIG_EDK2_TAG_OR_REV)"
	echo "   Packages path:  $(PACKAGES_PATH)"
	echo " $(BUILD_STR)" | \
		sed -e 's/ --/ -/g' -e 's/ -/ \n   /g' | sort | sed \
		-e 's/a /Architecture:   /g' \
		-e 's/b /Release:        /g' \
		-e 's/D /Option:         /g' \
		-e 's/pcd /Pcd:            /g' \
		-e 's/p /Payload:        /g' \
		-e 's/q /Build:          Quiet/' \
		-e 's/s /Build:          Silent/' \
		-e 's/t /Toolchain:      /'

prep: $(EDK2_PATH) $(EDK2_PLATFORMS_PATH) clean checktools logo gop_driver lan_rom ipxe_rom
ifneq ($(CCACHE),)
	rm -rf $(CCACHE_WRAP_DIR) && mkdir -p $(CCACHE_WRAP_DIR)
	for t in gcc gcc-ar objcopy; do \
		w=$(GCC_BIN)$$t; \
		printf '#!/bin/sh\nexec %s%s "$$@"\n' \
			"$$( [ $$t = gcc ] && echo '$(CCACHE) ' )" \
			"$(GCC_X64_PREFIX)$$t" > $$w; \
		chmod +x $$w; \
	done
endif
	cd $(WORKSPACE); \
		source $(EDK2_PATH)/edksetup.sh; \
		unset CC; $(MAKE) -C $(EDK2_PATH)/BaseTools 2>&1; \

$(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_GCC/FV/UEFIPAYLOAD.fd: \
	prep print
	cd $(WORKSPACE); \
		source $(EDK2_PATH)/edksetup.sh; \
		echo -n "EDK2: Building... "; \
		build -a IA32 -a X64 -b $(RELEASE_STR) $(BUILD_STR) \
			-y $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/UEFIPAYLOAD.txt; \
		if [ ! -f $@ ]; then \
			echo "Failed!"; \
			exit 1; \
		fi
		echo "Success!"; \

$(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/UniversalPayload.elf: \
	prep print
	cd $(WORKSPACE); \
		source $(EDK2_PATH)/edksetup.sh; \
		echo -n "EDK2: Building... "; \
		$(EDK2_PATH)/$(PAYLOAD_NAME)/UniversalPayloadBuild.sh -a IA32 -b $(RELEASE_STR) $(BUILD_STR)
		if [ ! -f $@ ]; then \
			echo "Failed!"; \
			exit 1; \
		fi
		echo "Success!"; \

$(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_COREBOOT/IA32/$(PAYLOAD_NAME)/ShimLayer/ShimLayer/DEBUG/ShimLayer.dll: \
		$(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/UniversalPayload.elf prep
	cd $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64 && \
		$(OBJCOPY) -I binary UniversalPayload.elf -O elf32-i386 -B i386 \
			$(EDK2_PATH)/$(PAYLOAD_NAME)/ShimLayer/UniversalPayload.o; \
	cd $(WORKSPACE) && \
		source $(EDK2_PATH)/edksetup.sh; \
		build -p $(PAYLOAD_NAME)/$(PAYLOAD_NAME).dsc -b $(RELEASE_STR) -a IA32 -a X64 \
			-m $(PAYLOAD_NAME)/ShimLayer/ShimLayer.inf \
			-t COREBOOT -D BOOTLOADER=COREBOOT -D SHIMLAYER=TRUE \
			-y $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/ShimLayer.txt

$(PAYLOAD_NAME): $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_GCC/FV/UEFIPAYLOAD.fd
	mv $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_GCC/FV/UEFIPAYLOAD.fd \
		../../../build/UEFIPAYLOAD.fd

UniversalPayload: $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_COREBOOT/IA32/$(PAYLOAD_NAME)/ShimLayer/ShimLayer/DEBUG/ShimLayer.dll
	mv $(WORKSPACE)/Build/$(PAYLOAD_NAME)X64/$(RELEASE_STR)_COREBOOT/IA32/$(PAYLOAD_NAME)/ShimLayer/ShimLayer/DEBUG/ShimLayer.dll \
		../../../build/ShimmedUniversalPayload.elf

clean:
	test -d $(WORKSPACE) && (cd $(WORKSPACE); rm -rf Build; rm -f Conf/tools_def.txt) || exit 0

distclean:
	rm -rf $(WORKSPACE)

.PHONY: $(EDK2_PATH) checktools logo $(PAYLOAD_NAME) UniversalPayload clean distclean

.PHONY: coreboot_capsule capsule_keys

coreboot_capsule: $(EDK2_PATH)
	test -n "$(COREBOOT_ROM)"
	test -n "$(COREBOOT_CAPSULE_OUT)"
	test -f "$(COREBOOT_ROM)"
	test -x "$(EDK2_PATH)/BaseTools/BinWrappers/PosixLike/GenerateCapsule"
	test -f "$(CAPSULE_SIGNER_PRIVATE_CERT_PATH)"
	test -f "$(CAPSULE_OTHER_PUBLIC_CERT_PATH)"
	test -f "$(CAPSULE_TRUSTED_PUBLIC_CERT_PATH)"
	rmap_rom="$${COREBOOT_CAPSULE_OUT%.cap}.rmap.rom"; \
	set -e; \
	if [ -f "$(EDK2_APPEND_RMAP_MANIFEST)" ]; then \
		python3 "$(EDK2_APPEND_RMAP_MANIFEST)" -o "$$rmap_rom" $(foreach r,$(CAPSULE_REGIONS),-r $(r)) "$(COREBOOT_ROM)"; \
	else \
		cp "$(COREBOOT_ROM)" "$$rmap_rom"; \
	fi; \
	embedded_driver_args=(); \
	if [ "$(CONFIG_DRIVERS_EFI_CAPSULE_EMBED_FMP_DXE)" = "y" ]; then \
		test -f "$(EDK2_FMP_DXE)"; \
		embedded_driver_args=( --embedded-driver "$(EDK2_FMP_DXE)" ); \
	fi; \
	fw_version=$$(( $(CONFIG_DRIVERS_EFI_MAIN_FW_VERSION) )); \
	if [ $$fw_version -eq 0 ]; then \
		if [[ "$(CAPSULE_LOCALVERSION)" =~ ^[^0-9]*([0-9]+)[.]([0-9]+) ]]; then \
			fw_version=$$(( (10#$${BASH_REMATCH[1]} << 16) | 10#$${BASH_REMATCH[2]} )); \
		fi; \
	fi; \
	lsv=$$(( $(CONFIG_DRIVERS_EFI_MAIN_FW_LSV) )); \
	if [ $$lsv -eq 0 ]; then \
		lsv=$$fw_version; \
	fi; \
	capflags=( --capflag PersistAcrossReset ); \
	if [ "$(CONFIG_DRIVERS_EFI_CAPSULE_INITIATE_RESET)" = "y" ]; then \
		capflags+=( --capflag InitiateReset ); \
	fi; \
	"$(EDK2_PATH)/BaseTools/BinWrappers/PosixLike/GenerateCapsule" -e -o "$(COREBOOT_CAPSULE_OUT)" \
		--guid "$(CAPSULE_GUID)" \
		"$${capflags[@]}" \
		--fw-version $$fw_version --lsv $$lsv \
		--signer-private-cert "$(CAPSULE_SIGNER_PRIVATE_CERT_PATH)" \
		--other-public-cert "$(CAPSULE_OTHER_PUBLIC_CERT_PATH)" \
		--trusted-public-cert "$(CAPSULE_TRUSTED_PUBLIC_CERT_PATH)" \
		"$${embedded_driver_args[@]}" \
		"$$rmap_rom"
