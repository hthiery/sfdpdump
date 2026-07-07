/* Naming/classification of SFDP parameter table IDs.
 *
 * Every parameter header carries a 16-bit ID formed as (ID_MSB << 8) | ID_LSB.
 * JESD216 itself only reserves the combinations below (MSB 0xFF paired with a
 * handful of JEDEC-assigned LSB values); every other (MSB, LSB) pair belongs
 * to whichever manufacturer JEDEC handed it out to; there is no arithmetic
 * relationship between the two bytes and a manufacturer's ordinary JEP106
 * RDID code (e.g. Macronix uses MSB=0xFF/LSB=0xC2 for its vendor table, which
 * happens to be its RDID byte, while ISSI uses MSB=0x02/LSB=0x9D; neither the
 * 0xFF pattern nor the bank number is guaranteed by the spec). The mapping
 * below was reverse engineered from real SFDP dumps cross-referenced with
 * public JEDEC manufacturer ID listings and is best-effort, not normative. */
#include <stdio.h>
#include <string.h>

#include "sfdp.h"

int sfdp_param_is_jedec_standard(uint16_t id)
{
	switch (id) {
	case SFDP_PARAM_ID_BASIC_FLASH:
	case SFDP_PARAM_ID_SECTOR_MAP:
	case SFDP_PARAM_ID_4B_ADDR_INSTR:
	case 0xff05: /* xSPI Profile 1.0 */
	case 0xff87: /* Status, Control and Configuration Register Map */
	case 0xff88: /* SCCR Map for Multi-Chip Packages */
	case 0xff09: /* Command Sequences to Change to Octal DDR (8D-8D-8D) mode */
	case 0xff0a: /* Command Sequences to Change to Quad (4S-4S-4S) mode */
		return 1;
	default:
		return 0;
	}
}

struct vendor_id {
	uint8_t id_lsb;
	const char *name;
};

/* ID_LSB values observed in the wild, cross-referenced against each
 * manufacturer's ordinary JEP106 RDID byte. */
static const struct vendor_id vendor_ids[] = {
	{ 0xc2, "Macronix" },
	{ 0x9d, "ISSI" },
	{ 0xbf, "SST" },
	{ 0x1f, "Adesto/Renesas" },
	{ 0x0b, "XTX" },
	{ 0x68, "Bohong" },
	{ 0x20, "XMC" },
	{ 0xb3, "Zetta" },
	{ 0xef, "Winbond" },
	{ 0x2c, "Micron" },
};

static const char *vendor_name_for_lsb(uint8_t lsb)
{
	for (size_t i = 0; i < sizeof(vendor_ids) / sizeof(vendor_ids[0]); i++) {
		if (vendor_ids[i].id_lsb == lsb)
			return vendor_ids[i].name;
	}
	return NULL;
}

void sfdp_param_name(uint16_t id, char *out, size_t outlen)
{
	switch (id) {
	case SFDP_PARAM_ID_BASIC_FLASH:
		snprintf(out, outlen, "Basic Flash Parameter Table");
		return;
	case SFDP_PARAM_ID_SECTOR_MAP:
		snprintf(out, outlen, "Sector Map Parameter Table");
		return;
	case SFDP_PARAM_ID_4B_ADDR_INSTR:
		snprintf(out, outlen, "4-Byte Address Instruction Table");
		return;
	case 0xff05:
		snprintf(out, outlen, "eXtended Serial Flash Parameters (xSPI Profile 1.0)");
		return;
	case 0xff87:
		snprintf(out, outlen, "Status, Control and Configuration Register Map");
		return;
	case 0xff88:
		snprintf(out, outlen, "SCCR Map for Multi-Chip Packages");
		return;
	case 0xff09:
		snprintf(out, outlen, "Command Sequences to Change to Octal DDR (8D-8D-8D) mode");
		return;
	case 0xff0a:
		snprintf(out, outlen, "Command Sequences to Change to Quad (4S-4S-4S) mode");
		return;
	default:
		break;
	}

	if (id == SFDP_PARAM_ID_MXIC_VENDOR) {
		snprintf(out, outlen, "Macronix Flash Parameter Table (vendor-specific)");
		return;
	}

	const char *vendor = vendor_name_for_lsb((uint8_t)(id & 0xff));
	if (vendor)
		snprintf(out, outlen, "Vendor-specific table (%s)", vendor);
	else
		snprintf(out, outlen, "Unrecognized vendor-specific table");
}
