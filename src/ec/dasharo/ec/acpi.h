/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef EC_DASHARO_EC_ACPI_H
#define EC_DASHARO_EC_ACPI_H

#include <ec/acpi/ec.h>

#define DASHARO_EC_REG_LSTE		0x03
#define DASHARO_EC_REG_LSTE_LID_STATE	0x01

int dasharo_ec_get_lid_state(void);

#endif /* EC_DASHARO_EC_ACPI_H */
