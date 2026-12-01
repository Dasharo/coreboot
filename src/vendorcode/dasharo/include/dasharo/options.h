/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef DASHARO_OPTIONS_H
#define DASHARO_OPTIONS_H

#include <commonlib/bsd/compiler.h>
#include <types.h>

#define SLEEP_TYPE_OPTION_S0IX	0
#define SLEEP_TYPE_OPTION_S3	1

#define FAN_CURVE_OPTION_SILENT 0
#define FAN_CURVE_OPTION_PERFORMANCE 1
#define FAN_CURVE_OPTION_OFF 2
#define FAN_CURVE_OPTION_CUSTOM 3

#define FAN_CURVE_OPTION_DEFAULT FAN_CURVE_OPTION_SILENT

/* Capacity of a fan curve, matches edk2's DASHARO_FAN_CURVE_MAX_POINTS */
#define FAN_CURVE_MAX_POINTS 4
#define FAN_CURVE_MAX_FANS 2

#define SLEEP_TYPE_OPTION_S0IX	0
#define SLEEP_TYPE_OPTION_S3	1

#define PCIE_BIFURCATION_OPTION_1X4 0
#define PCIE_BIFURCATION_OPTION_2X2 1
#define PCIE_BIFURCATION_OPTION_4X1 2

#define CAMERA_ENABLED_OPTION 1
#define CAMERA_DISABLED_OPTION 0

#define CAMERA_ENABLEMENT_DEFAULT CAMERA_ENABLED_OPTION

#define SERIAL_PORT_ENABLED_OPTION 1
#define SERIAL_PORT_DISABLED_OPTION 0

#define SERIAL_PORT_ENABLEMENT_DEFAULT SERIAL_PORT_ENABLED_OPTION

#define BATTERY_START_THRESHOLD_DEFAULT 95
#define BATTERY_STOP_THRESHOLD_DEFAULT 98

#define ALL_CORES_ACTIVE 0xff

enum cse_disable_mode {
	ME_MODE_ENABLE = 0,
	ME_MODE_DISABLE_HECI = 1,
	ME_MODE_DISABLE_HAP = 2,
	/* Not a variable value, but serves a purpose of disabling ME in boot flow */
	ME_MODE_DISABLE_HMRFPO = 10,
	ME_MODE_DISABLE_FDOPSS = 11
};

enum usb_port_power_opt {
	USB_PORT_ON_WHEN_POWERED = 0,
	USB_PORT_ALWAYS_ON = 1,
};

enum dgpu_state {
	IGPU_ONLY = 0,
	NVIDIA_OPTIMUS = 1,
	DGPU_ONLY = 2,
};

struct watchdog_config {
	bool wdt_enable;
	uint16_t wdt_timeout;
} __packed;

struct fan_point {
	uint8_t temp;
	uint8_t duty;
} __packed;

struct fan_curve {
	uint8_t point_count;
	struct fan_point points[FAN_CURVE_MAX_POINTS];
} __packed;

struct custom_fan_curves {
	struct fan_curve fans[FAN_CURVE_MAX_FANS];
} __packed;

struct battery_config {
	uint8_t start_threshold;
	uint8_t stop_threshold;
} __packed;

/* Attempts to wipe the SMMSTORE region in order to reset EFI options.
 * UEFIPayload will populate it with default values upon boot.
 *
 * Result:
 *  - CB_SUCCESS - Success
 *  - CB_ERR - Failure, including partial wipe
 */
enum cb_err dasharo_reset_options(void);

/* Looks up "power_on_after_fail" option and Dasharo/"PowerFailureState"
 * variable.
 *
 * Result (same as MAINBOARD_POWER_STATE_*):
 *  - 0 - stay powered OFF
 *  - 1 - power ON
 *  - 2 - restore previous state
 */
uint8_t dasharo_get_power_on_after_fail(void);

/* Looks up Dasharo/"UsbPortPower" variable.
 *
 * Result:
 *  - 0 - Only when powered on (default)
 *  - 1 - Always Enabled
 */
uint8_t dasharo_get_usb_port_power(void);

/* Looks up Dasharo/"BatteryBoost" variable.
 *
 * Result:
 *  - false - Battery does not supplement the AC adapter (default)
 *  - true  - Battery may supplement the AC adapter under load
 */
bool dasharo_get_battery_boost(void);

/* Looks up Dasharo/"PCIeResizeableBarsEnabled" variable if resizable PCIe BARs
 * support was enabled at compile-time.
 *
 * Result:
 *  - true  - resizeable PCIe BARs are supported and enabled
 *  - false - resizeable PCIe BARs are disabled or not supported
 */
bool dasharo_resizeable_bars_enabled(void);

/* Looks up Dasharo/"PcieBifurcation" variable if the bifurcation option was
 * enabled at compile time.
 *
 * Result:
 *  - 0 - 1x4 (default, also when the option is not supported)
 *  - 1 - 2x2
 */
uint8_t dasharo_get_pcie_bifurcation(void);

/* Looks up Dasharo/"RenderStandby" variable to check whether the Render
 * Standby (RC6) state should be enabled.
 *
 * Result:
 *  - true  - Render Standby is enabled and supported
 *  - false - Render Standby is disabled or not supported
 */
bool dasharo_render_standby_enabled(void);

/* Looks Dasharo/"LockBios" variable if bootmedia lock was enabled at compile
 * time.
 *
 * Result:
 *  - true  - bootmedia lock is supported and enabled
 *  - false - bootmedia lock is disabled or not supported
 */
bool is_vboot_locking_permitted(void);

/* Looks Dasharo/"IommuConfig" variable if early DMA protection lock was
 * enabled at compile time.
 *
 * Result:
 *  - true  - DMA protection is supported and enabled
 *  - false - DMA protection is disabled or not supported
 */
bool dma_protection_enabled(void);

/* Looks Dasharo/"MeMode" variable if ME should be enabeld or disabled.
 *
 * Result:
 *  - 0 - ME enabled
 *  - 1 - ME soft disabled
 *  - 2 - ME HAP disabled
 */
uint8_t cse_get_me_disable_mode(void);

/* Issues CMD_ME_OVERRIDE_SET EC command to set the FDOPSS strap and disable
 * the ME for 1 boot after the next do_full_reset().
 *
 * Result:
 *  - false - Failed
 *  - true  - ME will be disabled
 */
bool dasharo_fdopss_me_override_set(bool enable);

/* Looks Dasharo/"SmmBwp" variable if SMM BIOS Write Protection was
 * enabled at compile time.
 *
 * Result:
 *  - true  - DMA protection is supported and enabled
 *  - false - DMA protection is disabled or not supported
 */
bool is_smm_bwp_permitted(void);

/* Looks Dasharo/"WatchdogCOnfig" variable if OC Watchdog was
 * enabled at compile time.
 *
 * Result:
 *  - true  - DMA protection is supported and enabled
 *  - false - DMA protection is disabled or not supported
 */
void get_watchdog_config(struct watchdog_config *wdt_cfg);

/* Looks Dasharo/"WatchdogCOnfig" variable if PS/2 controller should be
 * enabled. The function should be called from mainboard code to disable
 * appropriate PNP device in devicetree.
 *
 * Result:
 *  - true  - PS/2 controller enabled
 *  - false - PS/2 controller disabled
 */
bool get_ps2_option(void);

/* Looks Dasharo/"SleepType" variable to check which sleep type should be
 * enabled.
 *
 * Result:
 *  - 0 - S0ix
 *  - 1 - S3
 */
uint8_t get_sleep_type_option(void);

/* Looks Dasharo/"FanCurveOption" variable to check which fan curve EC should
 * apply.
 *
 * Result:
 *  - 0 - Silent profile
 *  - 1 - Performance profile
 *  - 2 - Fans off
 *  - 3 - Custom curves, see get_custom_fan_curves()
 */
uint8_t get_fan_curve_option(void);
uint8_t get_fan2_curve_option(void);

/* Looks up Dasharo/"CustomFanCurve" variable, which holds one curve per fan,
 * and validates every curve: the point count must be the one
 * CMD_FAN_CURVE_SET takes, and the temperatures must be rising.
 *
 * Arguments:
 *  - curves - filled with the custom curves on success
 * Result:
 *  - true - curves are present and valid
 *  - false - curves missing or invalid, contents of curves are undefined
 */
bool get_custom_fan_curves(struct custom_fan_curves *curves);

/* Validates the curves, stores them in Dasharo/"CustomFanCurve" and selects
 * the custom curve in Dasharo/"FanCurveOption" for the first fan and in
 * Dasharo/"FanCurveOption2" for the second fan.
 *
 * Arguments:
 *  - curves - custom curves of all fans
 *  - fans_map - fans to select the custom curve for, bit 0 is the first
 *                  fan, bit 1 the second one
 * Result:
 *  - true - curves stored and selected
 *  - false - a curve is invalid or the variable store is not available
 */
bool set_custom_fan_curves(const struct custom_fan_curves *curves, uint8_t fans_map);

/* Looks Dasharo/"EnableCamera" variable to checkif camera USB port should be
 * emabled.
 *
 * Result:
 *  - true - camera enabled
 *  - false - camera disabled
 */
bool get_camera_option(void);

/* Looks Dasharo/"SerialPortEnable" (COM0) and "SerialPort2Enable" (COM1)
 * variables to check if the given serial port should be enabled.
 *
 * Arguments:
 *  - port - zero-based port number, as in the setup menu (0 - COM0, 1 - COM1)
 *
 * Result:
 *  - true - port enabled (also when the variable is missing, the option is
 *    not supported or the port number is unknown)
 *  - false - port disabled
 */
bool get_serial_port_option(unsigned int port);

/* Looks Dasharo/"EnableWifiBt" variable to check if WiFi and Bluetooth should
 * be enabled.
 *
 * Result:
 *  - true - Wireless radios enabled
 *  - false - Wireless radios disabled
 */
bool get_wireless_option(void);

/* Looks Dasharo/"BatteryConfig" variable to check battery configuration
 * (charge thresholds)
 *
 * Arguments:
 *  - bat_cfg - battery configuration parameters
 */
void get_battery_config(struct battery_config *bat_cfg);

/* Looks Dasharo/"Type2SN" variable to check if Serial Number was saved.
 *
 * Arguments:
 *  - serial_number - pointer where the serial number should be returned
 * Result:
 *  - true - Serial Number present in EFI variables
 *  - false -  Serial Number not present in EFI variables
 */
bool get_serial_number_from_efivar(char *serial_number);

/* Looks Dasharo/"Type1UUID" variable to check if system UUID was saved.
 *
 * Arguments:
 *  - uuid - pointer where the UUID should be returned
 * Result:
 *  - true - System UUID present in EFI variables
 *  - false -  SystemUUID not present in EFI variables
 */
bool get_uuid_from_efivar(uint8_t *uuid);

/* Looks up Dasharo/"MemoryProfile" variable to know which memory profile to
 * enable.
 *
 * Result (values of FSP_M_CONFIG::SpdProfileSelected):
 *  - 0 - Default SPD Profile
 *  - 1 - Custom Profile
 *  - 2 - XMP Profile 1
 *  - 3 - XMP Profile 2
 *  - 4 - XMP Profile 3
 *  - 5 - XMP User Profile 4
 *  - 6 - XMP User Profile 5
 */
uint8_t dasharo_get_memory_profile(void);

/* Looks up PciePwrMgmt field in APU/"ApuConfig" to know whether to enable
 * Clock Power Management, ASPM L0s and L1 features on PCI Express ports.
 *
 * Result:
 *  - true  - PM features on PCI express ports are enabled
 *  - false - PM features on PCI express ports are disabled
 */
bool dasharo_apu_pcie_pm_enabled(void);

/* Looks up WatchdogEnable and WatchdogTimeout fields in APU/"ApuConfig" to
 * know whether to enable watchdog on boot and what period to use.
 *
 * Result:
 *  - = 0 - watchdog is disabled
 *  - > 0 - watchdog is enabled and should be configured to reboot after
 *          returned number of seconds has passed
 */
uint16_t dasharo_apu_watchdog_timeout(void);

/* Looks up CorePerfBoost field in APU/"ApuConfig" to know whether to enable
 * CPU boost.
 *
 * Result:
 *  - true  - CPU boost should be enabled on boot
 *  - false - CPU boost should not be enabled on boot
 */
bool dasharo_apu_cpu_boost_enabled(void);

/* Looks Dasharo/"CoreActiveCount" variable to check how many cores should be
 * active.
 *
 *
 * Result:
 *  - Number of active cores
 */
uint8_t get_active_core_count_option(void);

/* Looks Dasharo/"SmallCoreActiveCount" variable to check how many small cores
 * should be active.
 *
 *
 * Result:
 *  - Number of active cores
 */
uint8_t get_active_small_core_count_option(void);

/* Looks Dasharo/"HyperThreading" variable to check Hyper-Threading should be
 * enabled.
 *
 *
 * Result:
 *  - true  - Hyper-Threading enabled
 *  - false - Hyper-Threading disabled
 */
bool get_hyper_threading_option(void);

/* Looks up Dasharo/"CpuThrottlingOffset" variable to return the CPU
 * TCC offset temperature.
 *
 * Arguments:
 *  - tcc_offset - default platform value of TCC offset
 * Result:
 *  returns uint8 - TCC offset from Tjmax
 */
uint8_t get_cpu_throttling_offset(uint8_t tcc_offset);

/*
 * Get dGPU mode option state
 *
 *
 * Result:
 *  - 0 - iGPU only
 *  - 1 - NVIDIA Optimus (iGPU + dGPU)
 *  - 2 - dGPU only
 */
enum dgpu_state dasharo_dgpu_state(void);

/* Looks Dasharo/"IBECC" variable to check In-Band ECC should be
 * enabled.
 *
 * Arguments:
 *  - default - default platform value of IBECC
 * Result:
 *  - true  - In-Band ECC enabled
 *  - false - In-Band ECC disabled
 */
bool get_ibecc_option(bool ibecc_default);

/* Looks up Dasharo/"DiskCapsulesBoot" EFI variable.  EDK removes this variable during boot.
 *
 * Result:
 *  - true  - EDK intends to process on-disk capsules and needs: lifting protections and access
 *            to whole flash
 *  - false - there are either no on-disk capsules or EDK hasn't discovered them (yet)
 */
bool dasharo_is_disk_capsules_boot(void);

/* Looks Dasharo/"STM" variable to check SMI Transfer Monitor (STM) should be
 * enabled.
 *
 * Result:
 *  - true  - STM enabled
 *  - false - STM disabled
 */
bool get_stm_option(void);

/* Sets Dasharo/"DGPUPresent" EFI variable so the payload can hide the dGPU power
 * option on units without a discrete GPU. Meant to be called from mainboard code
 * on boards that share a single image between iGPU and dGPU variants.
 *
 * Arguments:
 *  - present - true if a discrete GPU is present
 */
void dasharo_set_dgpu_present(bool present);

/*
 * Boards that can detect whether a discrete GPU is populated override this. The
 * default assumes a dGPU is present, so the option stays available on platforms
 * that do not implement detection. Useful for mainboards which contain variants
 * with and without a dGPU.
 */
bool dasharo_dgpu_present(void);

#endif /* DASHARO_OPTIONS_H */
