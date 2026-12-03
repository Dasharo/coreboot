/* SPDX-License-Identifier: GPL-2.0-or-later */

#include <cpu/x86/tsc.h>
#include <pc80/i8254.h>

unsigned long tsc_freq_mhz(void)
{
	static unsigned long freq_mhz;

	if (freq_mhz)
		return freq_mhz;

	/*
	 * The TSC runs at the host's rate, which QEMU doesn't advertise in a
	 * way we can rely on, so measure it against the PIT, like
	 * UNKNOWN_TSC_RATE does. This also gives payloads a real tick
	 * frequency in the timestamp table.
	 */
	freq_mhz = calibrate_tsc_with_pit();

	/* Same fallback as UNKNOWN_TSC_RATE: rather wait too long than too short. */
	if (!freq_mhz)
		freq_mhz = 5000;

	return freq_mhz;
}
