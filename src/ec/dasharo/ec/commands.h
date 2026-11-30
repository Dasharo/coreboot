/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef __ACPI__
#include <stdbool.h>
#include <stdint.h>
#endif

// SMFI commands

// Indicates that EC is ready to accept commands
#define CMD_NONE 0
// Probe for Dasharo EC protocol
#define CMD_PROBE 1
// Read board string
#define CMD_BOARD 2
// Read version string
#define CMD_VERSION 3
// Write bytes to console
#define CMD_PRINT 4
// Access SPI chip
#define CMD_SPI 5
// Reset EC
#define CMD_RESET 6
// Get fan speeds
#define CMD_FAN_GET 7
// Set fan speeds
#define CMD_FAN_SET 8
// Get keyboard map index
#define CMD_KEYMAP_GET 9
// Set keyboard map index
#define CMD_KEYMAP_SET 10
// Get LED value by index
#define CMD_LED_GET_VALUE 11
// Set LED value by index
#define CMD_LED_SET_VALUE 12
// Get LED color by index
#define CMD_LED_GET_COLOR 13
// Set LED color by index
#define CMD_LED_SET_COLOR 14
// Get LED matrix mode and speed
#define CMD_LED_GET_MODE 15
// Set LED matrix mode and speed
#define CMD_LED_SET_MODE 16
// Get key matrix state
#define CMD_MATRIX_GET 17
// Save LED settings to ROM
#define CMD_LED_SAVE 18
// Enable/disable no input mode
#define CMD_SET_NO_INPUT 19
// Set fan curve
#define CMD_FAN_CURVE_SET 20
// Get security state
#define CMD_SECURITY_GET 21,
// Set security state
#define CMD_SECURITY_SET 22,
// Set camera enablement
#define CMD_CAMERA_ENABLEMENT_SET 23
// Set WiFi + Bluetooth card enablement
#define CMD_WIFI_BT_ENABLEMENT_SET 24
// Get a persistent option by index
#define CMD_OPTION_GET 25
// Set a persistent option by index
#define CMD_OPTION_SET 26
// Drive the flash descriptor override strap (ME_WE)
#define CMD_ME_OVERRIDE_SET 27
#define CMD_FAN_CURVE_GET 28
#define CMD_FAN_CURVE_PENDING_SET 29
#define CMD_FAN_CURVE_COMMIT 30

#define FAN_CURVE_APPLIED 0
#define FAN_CURVE_PENDING 1

#define FAN_CURVE_FAN1 0
#define FAN_CURVE_FAN2 1

// Print command. Registers are unique for each command
#define CMD_PRINT_REG_FLAGS 2
#define CMD_PRINT_REG_LEN 3
#define CMD_PRINT_REG_DATA 4

// SPI command
// Read from SPI chip if set, write otherwise
#define CMD_SPI_FLAG_READ BIT(0)
// Disable SPI chip after executing command
#define CMD_SPI_FLAG_DISABLE BIT(1)
// Run firmware from scratch RAM if necessary
#define CMD_SPI_FLAG_SCRATCH BIT(2)
// Write to backup ROM instead
#define CMD_SPI_FLAG_BACKUP BIT(3)

#define CMD_LED_INDEX_ALL 0xFF

#ifndef __ACPI__


// Persistent option definitions
enum {
	OPT_POWER_ON_AC = 0,
	OPT_KBLED_LEVEL_I,
	OPT_KBLED_COLOR_I,
	OPT_BAT_THRESHOLD_START,
	OPT_BAT_THRESHOLD_STOP,
	OPT_ALLOW_BAT_BOOST,
	OPT_ALWAYS_ON_USB,
	OPT_GPU_MUX_CTRL,
	OPT_KB_PRIVACY,
	OPT_KB_PRIVACY_MAX_DELAY_MS,
	OPT_FIRST_BOOT_DONE,
	OPT_CAMERA_ENABLED,
	NUM_OPTIONS
};

uint8_t dasharo_ec_smfi_cmd(uint8_t cmd, uint8_t len, uint8_t *data);

// Read from UEFI, set to EC
void dasharo_ec_set_fan_curve(void);
// Read from EC, save to UEFI
void dasharo_ec_save_fan_curves(void);

uint8_t dasharo_read_option(uint8_t option, uint8_t *value);
uint8_t dasharo_ec_set_option(uint8_t option, uint8_t value);
// Read all EC-backed options from UEFI and set them in EC
void dasharo_ec_sync_options(void);
uint8_t dasharo_ec_read_version(uint8_t *data);
uint8_t dasharo_ec_read_board(uint8_t *data);

#endif
