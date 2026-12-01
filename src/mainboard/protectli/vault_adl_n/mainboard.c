/* SPDX-License-Identifier: GPL-2.0-only */

#include <arch/cpu.h>
#include <assert.h>
#include <bootstate.h>
#include <console/console.h>
#include <dasharo/options.h>
#include <delay.h>
#include <device/device.h>
#include <device/pci_ops.h>
#include <device/pnp.h>
#include <gpio.h>
#include <pc80/i8254.h>
#include <smbios.h>
#include <soc/gpio.h>
#include <soc/pci_devs.h>
#include <soc/ramstage.h>
#include <superio/ite/it8659e/chip.h>
#include <superio/ite/it8659e/it8659e.h>
#include <timer.h>
#include <variant/pcie.h>

#include <string.h>

const char *smbios_mainboard_product_name(void)
{
	if (CONFIG(BOARD_PROTECTLI_VP2430))
		return CONFIG(ENABLE_EMMC) ? "VP2430" : "VP2430e";

	if (CONFIG(BOARD_PROTECTLI_VP2440))
		return CONFIG(ENABLE_EMMC) ? "VP2440" : "VP2440e";

	if (CONFIG(BOARD_PROTECTLI_V2210))
		return CONFIG_MAINBOARD_SMBIOS_PRODUCT_NAME;

	/* The implementation below is for VP32XX boards only, handle the rest above. */
	if (!CONFIG(BOARD_PROTECTLI_VP32XX))
		dead_code();

	u32 tmp[13];
	const char *str = "Unknown Processor Name";

	if (cpu_have_cpuid()) {
		int i;
		struct cpuid_result res;
		if (cpu_cpuid_extended_level() >= 0x80000004) {
			int j = 0;
			for (i = 0; i < 3; i++) {
				res = cpuid(0x80000002 + i);
				tmp[j++] = res.eax;
				tmp[j++] = res.ebx;
				tmp[j++] = res.ecx;
				tmp[j++] = res.edx;
			}
			tmp[12] = 0;
			str = (const char *)tmp;
		}
	}

	if (strstr(str, "N100") != NULL)
		return CONFIG(ENABLE_EMMC) ? "VP3210" : "VP3210e";
	else if (strstr(str, "N305") != NULL)
		return CONFIG(ENABLE_EMMC) ? "VP3230" : "VP3230e";
	else
		return CONFIG_MAINBOARD_SMBIOS_PRODUCT_NAME;
}

/*
 * Disable the Super I/O UARTs turned off in the setup menu. The device nodes
 * are enabled in the devicetree, so clearing the flag here makes pnp_alt_enable()
 * clear the logical device's activate bit, hiding the port from the OS (ACPI
 * _STA is derived from that bit) as well. This runs in ramstage, so the console
 * UART still prints bootblock and romstage output.
 */
static const u8 serial_port_ldns[] = { IT8659E_SP1, IT8659E_SP2 };

static void disable_serial_ports(void)
{
	const u8 *ldns = serial_port_ldns;

	if (!CONFIG(DASHARO_SERIAL_PORT_TOGGLE))
		return;

	for (unsigned int i = 0; i < ARRAY_SIZE(serial_port_ldns); i++) {
		struct device *dev;

		if (get_serial_port_option(i))
			continue;

		dev = dev_find_slot_pnp(0x2e, ldns[i]);
		if (!dev) {
			printk(BIOS_WARNING, "COM%u: device not found, can't disable\n", i);
			continue;
		}

		printk(BIOS_INFO, "COM%u: disabled in setup\n", i);
		dev->enabled = 0;
	}
}

/*
 * Clearing the activate bit is not enough to hide a port from the OS. ACPI _STA
 * reports an inactive logical device as present and the OS' PNP core activates
 * it again, with automatically assigned resources. Unmap the disabled ports
 * too, the DSDT reports such a port as not present. The devices have their
 * operations set up only after the enumeration, so this can't be done in
 * disable_serial_ports().
 */
static void unmap_disabled_serial_ports(void *unused)
{
	if (!CONFIG(DASHARO_SERIAL_PORT_TOGGLE))
		return;

	for (unsigned int i = 0; i < ARRAY_SIZE(serial_port_ldns); i++) {
		struct device *dev;

		if (get_serial_port_option(i))
			continue;

		dev = dev_find_slot_pnp(0x2e, serial_port_ldns[i]);
		if (!dev || !dev->ops || !dev->ops->ops_pnp_mode)
			continue;

		pnp_enter_conf_mode(dev);
		pnp_set_logical_device(dev);
		pnp_set_enable(dev, 0);
		pnp_set_iobase(dev, PNP_IDX_IO0, 0);
		pnp_exit_conf_mode(dev);
	}
}

BOOT_STATE_INIT_ENTRY(BS_DEV_ENABLE, BS_ON_EXIT, unmap_disabled_serial_ports, NULL);

void mainboard_silicon_init_params(FSP_S_CONFIG *params)
{
	disable_serial_ports();

	memset(params->PcieRpEnableCpm, 0, sizeof(params->PcieRpEnableCpm));
	memset(params->PcieRpPmSci, 0, sizeof(params->PcieRpPmSci));

	memset(params->CpuPcieRpEnableCpm, 0, sizeof(params->CpuPcieRpEnableCpm));
	memset(params->CpuPcieClockGating, 0, sizeof(params->CpuPcieClockGating));
	memset(params->CpuPciePowerGating, 0, sizeof(params->CpuPciePowerGating));
	memset(params->CpuPcieRpPmSci, 0, sizeof(params->CpuPcieRpPmSci));

	// Max payload 256B
	memset(params->PcieRpMaxPayload, 1, sizeof(params->PcieRpMaxPayload));

	if (CONFIG(BOARD_PROTECTLI_VP32XX)) {
		/*
		 * CLKREQs connected only to RP3 and RP7, but other CLKREQs are
		 * pulled to GND, So it should be fine to enable CPM on all RPs.
		 */
		params->PcieRpEnableCpm[0] = 1;
		params->PcieRpEnableCpm[2] = 1;
		params->PcieRpEnableCpm[4] = 1;
		params->PcieRpEnableCpm[6] = 1;
		params->PcieRpEnableCpm[9] = 1;
	}

	if (CONFIG(BOARD_PROTECTLI_VP2440)) {
		/*
		 * All PCIe ports have an exclusive CLKREQ.
		 */
		params->PcieRpEnableCpm[0] = 1;
		params->PcieRpEnableCpm[6] = 1;
		params->PcieRpEnableCpm[8] = 1;
		/*
		 * Some WiFi cards do not get detected if CPM is enabled.
		 * params->PcieRpEnableCpm[10] = 1;
		 */
		params->PcieRpEnableCpm[11] = 1;

		/*
		 * VP2430 does not have clock gating, because not all CLKREQs are
		 * connected. In tests, this meant that network performance was higher.
		 * Disable clock gating manually on VP2440 to make it perform in line
		 * with VP2430.
		 */
		params->PchPcieClockGating = false;
		params->PchPciePowerGating = false;
	}

	// Enable port reset message on Type-C ports
	params->PortResetMessageEnable[4] = 1;
	params->PortResetMessageEnable[5] = 1;

	/*
	 * Configure AUX bias pads in FPS-S, because coreboot would do it too
	 * late and cause the Type-C displays to not work.
	 */
	params->IomTypeCPortPadCfg[0] = 0x09020016; // GPP_A22
	params->IomTypeCPortPadCfg[1] = 0x09020015; // GPP_A21

	if (!CONFIG(BOARD_PROTECTLI_VP2440)) {
		params->IomTypeCPortPadCfg[2] = 0x0902000F; // GPP_A15
		params->IomTypeCPortPadCfg[3] = 0x0902000E; // GPP_A14
	}

	if (!CONFIG(ENABLE_EMMC)) {
		params->ScsEmmcEnabled = 0;
		pcidev_path_on_root(PCH_DEVFN_EMMC)->enabled = 0;
	}

	if (CONFIG(BOARD_PROTECTLI_V2210)) {
		/*
		 * Right stacked Type-A uses TCSS port 1 (second TCSS, 0-indexed).
		 * IOM must be told this is Type-A or it waits for CC assertion
		 * indefinitely, leaving SS02 at Rx.Detect.
		 * USB2 companion is usb2_port6 (usb2_ports[5]).
		 */
		params->EnableTcssCovTypeA[1] = 1;
		params->MappingPchXhciUsbA[1] = 6;
	}

	if (CONFIG(BOARD_PROTECTLI_V2210)) {
		const uint8_t bifurcation = variant_pcie_bifurcation();
		struct device *rp9 = pcidev_path_on_root(PCH_DEVFN_PCIE9);
		struct device *rp11 = pcidev_path_on_root(PCH_DEVFN_PCIE11);
		struct device *sata = pcidev_path_on_root(PCH_DEVFN_SATA);

		/*
		 * SATA port 1 can only use lane 0 of the M.2 slot. Keep the
		 * controller off when that lane belongs to a PCIe root port (slot
		 * split) or when PEDET (GPP_A12, SATAXPCIE1, pulled up by R74)
		 * reports a PCIe device: 1 = PCIe, 0 = SATA. The pad stays in
		 * native mode; its RX state is valid regardless of the pad mode.
		 */
		if (sata && sata->enabled &&
		    (bifurcation != PCIE_BIFURCATION_OPTION_1X4 || gpio_get(GPP_A12))) {
			printk(BIOS_INFO, "M.2 slot: %s, SATA disabled\n",
			       bifurcation != PCIE_BIFURCATION_OPTION_1X4 ? "split" : "PCIe device");
			params->SataEnable = 0;
			sata->enabled = 0;
		}

		/*
		 * When split, RP9 has the M.2 slot's last lanes (2-3 in 2x2, 3 in 4x1),
		 * which have no CLKREQ# (the slot's only one goes with lane 0).
		 * L1 substates need CLKREQ#, so turn them off. 0 = disabled.
		 */
		if (bifurcation != PCIE_BIFURCATION_OPTION_1X4)
			params->PcieRpL1Substates[8] = 0;

		if (bifurcation == PCIE_BIFURCATION_OPTION_2X2 && rp9) {
			rp9->smbios_slot_designation = "M.2 NVMe lanes 2-3";
			rp9->smbios_slot_data_width = SlotDataBusWidth2X;
		}

		if (bifurcation == PCIE_BIFURCATION_OPTION_4X1) {
			if (rp9) {
				rp9->smbios_slot_designation = "M.2 NVMe lane 3";
				rp9->smbios_slot_data_width = SlotDataBusWidth1X;
			}
			if (rp11) {
				rp11->smbios_slot_designation = "M.2 NVMe lane 1";
				rp11->smbios_slot_data_width = SlotDataBusWidth1X;
			}
		}
	}

	// PMC-PD controller
	params->PmcPdEnable = 1;

	// IOM USB config
	params->PchUsbOverCurrentEnable = 0;
}

#define PCIE_LNKCAP_DLLLARC	(1 << 20)	/* Data Link Layer Link Active Reporting */
#define PCIE_LNKSTA_DLLLA	(1 << 13)	/* Data Link Layer Link Active */
#define M2_RP_COUNT		4
#define M2_LINK_UP_TIMEOUT_MS	200
#define M2_LINK_READY_DELAY_MS	100
#define M2_LINK_DISABLE_MS	10
#define M2_RETRAIN_ATTEMPTS	3

static pci_devfn_t m2_rp(unsigned int fn)
{
	return PCI_DEV(0, PCH_DEV_SLOT_PCIE_1, fn);
}

static void m2_set_link_disable(const u16 *cap, unsigned int fn, bool disable)
{
	const u16 reg = cap[fn] + PCI_EXP_LNKCTL;
	u16 lnkctl = pci_s_read_config16(m2_rp(fn), reg);

	if (disable)
		lnkctl |= PCI_EXP_LNKCTL_LD;
	else
		lnkctl &= ~PCI_EXP_LNKCTL_LD;

	pci_s_write_config16(m2_rp(fn), reg, lnkctl);
}

/* Wait for the links in the mask to come up. Returns the ones still down. */
static unsigned int m2_wait_links(const u16 *cap, unsigned int pending)
{
	struct stopwatch sw;
	unsigned int fn;

	stopwatch_init_msecs_expire(&sw, M2_LINK_UP_TIMEOUT_MS);
	do {
		for (fn = 0; fn < M2_RP_COUNT; fn++) {
			if ((pending & (1 << fn)) &&
			    (pci_s_read_config16(m2_rp(fn), cap[fn] + PCI_EXP_LNKSTA) &
			     PCIE_LNKSTA_DLLLA))
				pending &= ~(1 << fn);
		}
	} while (pending && !stopwatch_expired(&sw));

	return pending;
}

/*
 * The M.2 slot's PERST# is PLTRST#, released long before SRCCLK0 runs in a
 * split mode: the carrier leaves CLKREQ0# undriven, so the clock only starts
 * once FSP-M makes it free running. Some drives come out of reset without a
 * reference clock and then fail to train, so on some boots nothing is found
 * behind the root port. Wait for the links of the slot's root ports
 * (RP9-RP12) to come up. Restart training on the ones that do not, now
 * that the clock is stable, by disabling and re-enabling the link: a hot
 * reset is sent in-band and cannot reach a device over a link that is
 * down. Then wait the 100 ms the PCIe spec requires between link up (above
 * 5 GT/s) and the first configuration request, as nothing else does before
 * the root ports are probed.
 */
static void wait_for_m2_links(void *unused)
{
	u16 cap[M2_RP_COUNT] = { 0 };
	unsigned int present = 0, down;
	unsigned int fn, attempt;

	if (!CONFIG(BOARD_PROTECTLI_V2210))
		return;

	for (fn = 0; fn < M2_RP_COUNT; fn++) {
		if (pci_s_read_config16(m2_rp(fn), PCI_VENDOR_ID) == 0xffff)
			continue;

		cap[fn] = pci_s_find_capability(m2_rp(fn), PCI_CAP_ID_PCIE);
		if (cap[fn] &&
		    (pci_s_read_config32(m2_rp(fn), cap[fn] + PCI_EXP_LNKCAP) &
		     PCIE_LNKCAP_DLLLARC))
			present |= 1 << fn;
	}

	if (!present)
		return;

	down = m2_wait_links(cap, present);

	for (attempt = 1; down && attempt <= M2_RETRAIN_ATTEMPTS; attempt++) {
		printk(BIOS_INFO, "M.2 slot: links down (fn mask) 0x%x, retrain %u\n",
		       down, attempt);

		for (fn = 0; fn < M2_RP_COUNT; fn++) {
			if (down & (1 << fn))
				m2_set_link_disable(cap, fn, true);
		}
		mdelay(M2_LINK_DISABLE_MS);
		for (fn = 0; fn < M2_RP_COUNT; fn++) {
			if (down & (1 << fn))
				m2_set_link_disable(cap, fn, false);
		}

		down = m2_wait_links(cap, down);
	}

	printk(BIOS_INFO, "M.2 slot: links up (fn mask) 0x%x, down 0x%x\n",
	       present & ~down, down);

	if (present & ~down)
		mdelay(M2_LINK_READY_DELAY_MS);
}

BOOT_STATE_INIT_ENTRY(BS_DEV_ENUMERATE, BS_ON_ENTRY, wait_for_m2_links, NULL);

static void mainboard_final(void *chip_info)
{
	if (CONFIG(BEEP_ON_BOOT))
		beep(1500, 100);
}

static void set_fan_curve(struct ite_ec_fan_config *fan, uint8_t fan_curve)
{
	switch (fan_curve) {
	case FAN_CURVE_OPTION_OFF:
		fan->mode = FAN_MODE_OFF;
		break;
	case FAN_CURVE_OPTION_PERFORMANCE:
		fan->smart.pwm_start += 20;
		fan->smart.tmp_full -= 10;
		fan->smart.tmp_off -= 10;
		fan->smart.tmp_start -= 10;
		break;
	case FAN_CURVE_OPTION_SILENT:
		/* Do nothing, it is the default */
	default:
		break;
	}
}

static void mainboard_enable(struct device *dev)
{
	struct superio_ite_it8659e_config *ite_cfg;
	struct device *ite_ec = dev_find_slot_pnp(0x2e, IT8659E_EC);
	uint8_t fan_curve = get_fan_curve_option();

	if (ite_ec && ite_ec->chip_info) {
		ite_cfg = (struct superio_ite_it8659e_config *)ite_ec->chip_info;
		set_fan_curve(&ite_cfg->ec.fan[0], fan_curve);
		if (CONFIG(BOARD_PROTECTLI_VP32XX))
			set_fan_curve(&ite_cfg->ec.fan[1], fan_curve);
	}
}

struct chip_operations mainboard_ops = {
	.final = mainboard_final,
	.enable_dev = mainboard_enable
};
