/* SPDX-License-Identifier: GPL-2.0-or-later */

#include <mainboard/variants.h>
#include <ec/dasharo/ec/commands.h>
#include <ec/acpi/ec.h>
#include <ec/dasharo/ec/acpi.h>
#include <gpio.h>
#include <dasharo/options.h>
#include <device/pci_ids.h>
#include <device/pci_ops.h>
#include <device/pci_def.h>
#include <smbios.h>
#include <soc/intel/common/reset.h>

void variant_devtree_update(void)
{
	struct device *i2c_amp_dev = pcidev_on_root(0x19, 1);
	if (i2c_amp_dev) {
		bool have_smartamp = !gpio_get(GPP_E00);
		i2c_amp_dev->enabled = have_smartamp;
	}

	struct device *dgpu_dev = pcidev_on_root(0x01, 0);
	if (dgpu_dev) {
	        dgpu_dev->enabled = dasharo_dgpu_state() != IGPU_ONLY;
	        printk(BIOS_DEBUG, "dgpu_dev->enabled: %d\n", dgpu_dev->enabled);
	}
}

static void set_dgpu_only(void)
{
	uint8_t initial_option_state = 99;
	bool dgpu_only = dasharo_dgpu_state() == DGPU_ONLY;
	bool mux_state_known;

	mux_state_known = !dasharo_read_option(OPT_GPU_MUX_CTRL, &initial_option_state) &&
			  initial_option_state <= 1;
	printk(BIOS_DEBUG, "MUX_CTRL_BIOS state in coreboot: %d\n", initial_option_state);

	dasharo_ec_set_option(OPT_GPU_MUX_CTRL, dgpu_only);

	/*
	 * If the MUX_CTRL_BIOS option needed to be changed to match the settings, we need a
	 * global reset
	 */
	if (mux_state_known && initial_option_state != dgpu_only) {
		printk(BIOS_INFO, "dGPU Only mode %s - calling global reset to toggle EC display mux\n",
		       dgpu_only ? "selected" : "disabled");
		do_global_reset();
	}

	printk(BIOS_DEBUG, "dgpu_state = %d, option_index = %d, option_value = %d; global reset%s called \n",
	       dasharo_dgpu_state(), OPT_GPU_MUX_CTRL, initial_option_state, initial_option_state>1 ? " not" : ""
	);
}

void variant_final(void)
{
	struct device *dgpu_rp_dev = pcidev_on_root(0x01, 0);
	if (!dgpu_rp_dev) {
		printk(BIOS_DEBUG, "RP12 not present, skipping dGPU check\n");
	} else {
		struct device *dgpu_dev = pcidev_path_behind(dgpu_rp_dev->downstream, PCI_DEVFN(0, 0));
		/*
		 * The dGPU may fail to come up after changing from iGPU mode to dGPU
		 * mode. If that happens, we need to kick the platform via global reset.
		 */
		if (!dgpu_dev && dasharo_dgpu_state() != IGPU_ONLY) {
			printk(BIOS_DEBUG, "dGPU did not come up! Kicking the platform to work around it\n");
			do_global_reset();
		} else {
			printk(BIOS_DEBUG, "dGPU is up.\n");
		}
	}

	set_dgpu_only();

}

void smbios_fill_dimm_locator(const struct dimm_info *dimm,
	struct smbios_type17 *t)
{
	switch (dimm->ctrlr_num) {
	case 0:
		t->device_locator = smbios_add_string(t->eos, "RAM1");
		break;
	case 1:
		t->device_locator = smbios_add_string(t->eos, "RAM2");
		break;
	default:
		t->device_locator = smbios_add_string(t->eos, "UNKNOWN");
		break;
	}
}
