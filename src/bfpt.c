/* Field-level decode tables for the Basic Flash Parameter Table (SFDP id
 * 0xff00) and the Sector Map Parameter Table (SFDP id 0xff81), per JEDEC
 * JESD216 (revisions B/C/D). */
#include <math.h>
#include <stdio.h>

#include "field.h"
#include "util.h"

#define N_ELEM(a) (sizeof(a) / sizeof((a)[0]))

#define FIELD(m, d) \
	{ .mask = (m), .description = (d), .comments = NULL, .n_comments = 0, .decoder = DEC_NONE }
#define FIELD_C(m, d, c) \
	{ .mask = (m), .description = (d), .comments = (c), .n_comments = N_ELEM(c), .decoder = DEC_NONE }
#define FIELD_D(m, d, dec) \
	{ .mask = (m), .description = (d), .comments = NULL, .n_comments = 0, .decoder = (dec) }

static const char *const comment_support[] = { "not supported", "supported" };
static const char *const comment_erase_size[] = {
	"Reserved", "4KB erase supported", "Reserved", "4KB erase not supported"
};
static const char *const comment_write_granularity[] = { "1 Byte", "64 Byte or larger" };
static const char *const comment_volatile_sr[] = {
	"not required", "required: 00h must be written to the status register"
};
static const char *const comment_we_instr[] = { "use 50h opcode", "use 06h opcode" };
static const char *const comment_addr_bytes[] = {
	"3-Byte only", "3 or 4-Byte", "4-Byte only", "Reserved"
};

/* DWORD 1 */
static const struct field dword1[] = {
	FIELD_C(0x00000003, "Block/Sector Erase Sizes", comment_erase_size),
	FIELD_C(0x00000004, "Write Granularity", comment_write_granularity),
	FIELD_C(0x00000008, "Volatile Status Register Block Protect Bits", comment_volatile_sr),
	FIELD_C(0x00000010, "WE Instruction Select for Writing to Volatile SR", comment_we_instr),
	FIELD  (0x000000e0, "Unused"),
	FIELD  (0x0000ff00, "4KB Erase Instruction"),
	FIELD_C(0x00010000, "Supports (1-1-2) Fast Read", comment_support),
	FIELD_C(0x00060000, "Address Bytes", comment_addr_bytes),
	FIELD_C(0x00080000, "Supports Double Transfer Rate (DTR) Clocking", comment_support),
	FIELD_C(0x00100000, "Supports (1-2-2) Fast Read", comment_support),
	FIELD_C(0x00200000, "Supports (1-4-4) Fast Read", comment_support),
	FIELD_C(0x00400000, "Supports (1-1-4) Fast Read", comment_support),
	FIELD  (0x00800000, "Unused"),
	FIELD  (0xff000000, "Unused"),
};

/* DWORD 2 */
static const struct field dword2[] = {
	FIELD_D(0xffffffff, "Flash Memory Density", DEC_DENSITY),
};

/* DWORD 3 */
static const struct field dword3[] = {
	FIELD(0x0000001f, "(1-4-4) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x000000e0, "(1-4-4) Fast Read Number of Mode Bits"),
	FIELD(0x0000ff00, "(1-4-4) Fast Read Instruction"),
	FIELD(0x001f0000, "(1-1-4) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x00e00000, "(1-1-4) Fast Read Number of Mode Bits"),
	FIELD(0xff000000, "(1-1-4) Fast Read Instruction"),
};

/* DWORD 4 */
static const struct field dword4[] = {
	FIELD(0x0000001f, "(1-1-2) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x000000e0, "(1-1-2) Fast Read Number of Mode Bits"),
	FIELD(0x0000ff00, "(1-1-2) Fast Read Instruction"),
	FIELD(0x001f0000, "(1-2-2) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x00e00000, "(1-2-2) Fast Read Number of Mode Bits"),
	FIELD(0xff000000, "(1-2-2) Fast Read Instruction"),
};

/* DWORD 5 */
static const struct field dword5[] = {
	FIELD_C(0x00000001, "Supports (2-2-2) Fast Read", comment_support),
	FIELD  (0x0000000e, "Reserved"),
	FIELD_C(0x00000010, "Supports (4-4-4) Fast Read", comment_support),
	FIELD  (0x000000e0, "Reserved"),
	FIELD  (0x0000ff00, "Reserved"),
	FIELD  (0x00ff0000, "Reserved"),
	FIELD  (0xff000000, "Reserved"),
};

/* DWORD 6 */
static const struct field dword6[] = {
	FIELD(0x000000ff, "Reserved"),
	FIELD(0x0000ff00, "Reserved"),
	FIELD(0x000f0000, "(2-2-2) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x00f00000, "(2-2-2) Fast Read Number of Mode Bits"),
	FIELD(0xff000000, "(2-2-2) Fast Read Instruction"),
};

/* DWORD 7 */
static const struct field dword7[] = {
	FIELD(0x000000ff, "Reserved"),
	FIELD(0x0000ff00, "Reserved"),
	FIELD(0x000f0000, "(4-4-4) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x00f00000, "(4-4-4) Fast Read Number of Mode Bits"),
	FIELD(0xff000000, "(4-4-4) Fast Read Instruction"),
};

/* DWORD 8 */
static const struct field dword8[] = {
	FIELD_D(0x000000ff, "Erase Type 1 Size", DEC_ERASE_SIZE),
	FIELD  (0x0000ff00, "Erase Type 1 Instruction"),
	FIELD_D(0x00ff0000, "Erase Type 2 Size", DEC_ERASE_SIZE),
	FIELD  (0xff000000, "Erase Type 2 Instruction"),
};

/* DWORD 9 */
static const struct field dword9[] = {
	FIELD_D(0x000000ff, "Erase Type 3 Size", DEC_ERASE_SIZE),
	FIELD  (0x0000ff00, "Erase Type 3 Instruction"),
	FIELD_D(0x00ff0000, "Erase Type 4 Size", DEC_ERASE_SIZE),
	FIELD  (0xff000000, "Erase Type 4 Instruction"),
};

/* DWORD 10 -- JESD216A */
static const struct field dword10[] = {
	FIELD(0x0000000f, "Multiplier from Typical Erase Time to Max Erase Time"),
	FIELD(0x000007f0, "Erase Type 1, Typical time"),
	FIELD(0x0003f800, "Erase Type 2, Typical time"),
	FIELD(0x01fc0000, "Erase Type 3, Typical time"),
	FIELD(0xfe000000, "Erase Type 4, Typical time"),
};

/* DWORD 11 */
static const struct field dword11[] = {
	FIELD(0x0000000f, "Multiplier from Typical Time to Max Time for Page/Byte Program"),
	FIELD(0x000000f0, "Page Size"),
	FIELD(0x00003f00, "Page Program Typical Time"),
	FIELD(0x0007c000, "Byte Program Typical Time, First Byte"),
	FIELD(0x00f80000, "Byte Program Typical Time, Additional Byte"),
	FIELD(0x7f000000, "Chip Erase Typical Time"),
	FIELD(0x80000000, "Reserved"),
};

/* DWORD 12 */
static const struct field dword12[] = {
	FIELD  (0x0000000f, "Prohibited Operations During Program Suspend"),
	FIELD  (0x000000f0, "Prohibited Operations During Erase Suspend"),
	FIELD  (0x00000100, "Reserved"),
	FIELD  (0x00001e00, "Program Resume to Suspend Interval"),
	FIELD  (0x000fe000, "Suspend In-Progress Program Max Latency"),
	FIELD  (0x00f00000, "Erase Resume to Suspend Interval"),
	FIELD  (0x7f000000, "Suspend In-Progress Erase Max Latency"),
	FIELD_C(0x80000000, "Suspend/Resume Supported", comment_support),
};

/* DWORD 13 */
static const struct field dword13[] = {
	FIELD(0x000000ff, "Program Resume Instruction"),
	FIELD(0x0000ff00, "Program Suspend Instruction"),
	FIELD(0x00ff0000, "Resume Instruction"),
	FIELD(0xff000000, "Suspend Instruction"),
};

/* DWORD 14 */
static const struct field dword14[] = {
	FIELD  (0x00000003, "Reserved"),
	FIELD  (0x000000fc, "Status Register Polling Device Busy"),
	FIELD  (0x00007f00, "Exit Deep Powerdown to Next Operation Delay"),
	FIELD  (0x007f8000, "Exit Deep Powerdown Instruction"),
	FIELD  (0x7f800000, "Enter Deep Powerdown Instruction"),
	FIELD_C(0x80000000, "Deep Powerdown Supported", comment_support),
};

/* DWORD 15 */
static const struct field dword15[] = {
	FIELD  (0x0000000f, "0-4-4 / 4-4-4 Mode Disable Sequences"),
	FIELD  (0x000001f0, "0-4-4 / 4-4-4 Mode Enable Sequences"),
	FIELD_C(0x00000200, "0-4-4 Mode Supported", comment_support),
	FIELD  (0x0000fc00, "0-4-4 Mode Exit Method"),
	FIELD  (0x000f0000, "0-4-4 Mode Entry Method"),
	FIELD  (0x00700000, "Quad Enable Requirements (QER)"),
	FIELD  (0x00800000, "HOLD or RESET Disable"),
	FIELD  (0xff000000, "Reserved"),
};

/* DWORD 16 */
static const struct field dword16[] = {
	FIELD(0x0000007f, "Volatile or Non-Volatile Register and Write Enable Instruction for Status Register 1"),
	FIELD(0x00000080, "Reserved"),
	FIELD(0x00003f00, "Soft Reset and Rescue Sequence Support"),
	FIELD(0x00ffc000, "Exit 4-Byte Addressing"),
	FIELD(0xff000000, "Enter 4-Byte Addressing"),
};

/* DWORD 17 -- JESD216C */
static const struct field dword17[] = {
	FIELD(0x0000001f, "(1-8-8) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x000000e0, "(1-8-8) Fast Read Number of Mode Clocks"),
	FIELD(0x0000ff00, "(1-8-8) Fast Read Instruction"),
	FIELD(0x001f0000, "(1-1-8) Fast Read Number of Wait States (dummy clocks)"),
	FIELD(0x00e00000, "(1-1-8) Fast Read Number of Mode Clocks"),
	FIELD(0xff000000, "(1-1-8) Fast Read Instruction"),
};

/* DWORD 18 */
static const struct field dword18[] = {
	FIELD  (0x0003ffff, "Reserved"),
	FIELD  (0x007c0000, "Variable Output Driver Strength"),
	FIELD  (0x00800000, "JEDEC SPI Protocol Reset (In-Band Reset)"),
	FIELD  (0x03000000, "Data Strobe Waveforms in STR Mode"),
	FIELD_C(0x04000000, "Data Strobe support for QPI STR mode (4S-4S-4S)", comment_support),
	FIELD_C(0x08000000, "Data Strobe support for QPI DTR mode (4S-4D-4D)", comment_support),
	FIELD  (0x10000000, "Reserved"),
	FIELD  (0x60000000, "Octal DTR (8D-8D-8D) Command and Command Extension"),
	FIELD  (0x80000000, "Byte Order in 8D-8D-8D mode"),
};

/* DWORD 19 */
static const struct field dword19[] = {
	FIELD  (0x0000000f, "8S-8S-8S Mode Disable Sequences"),
	FIELD  (0x000001f0, "8S-8S-8S Mode Enable Sequences"),
	FIELD_C(0x00000200, "0-8-8 Mode Supported", comment_support),
	FIELD  (0x0000fc00, "0-8-8 Mode Exit Method"),
	FIELD  (0x000f0000, "0-8-8 Mode Entry Method"),
	FIELD  (0x00700000, "Octal Enable Requirements"),
	FIELD  (0xff800000, "Reserved"),
};

/* DWORD 20 */
static const struct field dword20[] = {
	FIELD(0x0000000f, "Max Speed, 4S-4S-4S, No Data Strobe"),
	FIELD(0x000000f0, "Max Speed, 4S-4S-4S, With Data Strobe"),
	FIELD(0x00000f00, "Max Speed, 4S-4D-4D, No Data Strobe"),
	FIELD(0x0000f000, "Max Speed, 4S-4D-4D, With Data Strobe"),
	FIELD(0x000f0000, "Max Speed, 8S-8S-8S, No Data Strobe"),
	FIELD(0x00f00000, "Max Speed, 8S-8S-8S, With Data Strobe"),
	FIELD(0x0f000000, "Max Speed, 8D-8D-8D, No Data Strobe"),
	FIELD(0xf0000000, "Max Speed, 8D-8D-8D, With Data Strobe"),
};

#define DW(x) { x, N_ELEM(x) }

const struct dword_fields bfpt_dwords[] = {
	DW(dword1),  DW(dword2),  DW(dword3),  DW(dword4),  DW(dword5),
	DW(dword6),  DW(dword7),  DW(dword8),  DW(dword9),  DW(dword10),
	DW(dword11), DW(dword12), DW(dword13), DW(dword14), DW(dword15),
	DW(dword16), DW(dword17), DW(dword18), DW(dword19), DW(dword20),
};
const size_t bfpt_n_dwords = N_ELEM(bfpt_dwords);

/* Sector Map Parameter Table: alternating descriptor-header / address DWORDs. */
static const struct field sector_map_header[] = {
	FIELD(0x00000001, "Descriptor Sequence End Indicator"),
	FIELD(0x00000002, "Descriptor Type"),
	FIELD(0x000000fc, "Reserved"),
	FIELD(0x0000ff00, "Configuration Detection Command Instruction"),
	FIELD(0x000f0000, "Configuration Detection Command Read Latency, in clock cycles"),
	FIELD(0x00300000, "Reserved"),
	FIELD(0x00c00000, "Configuration Detection Command Address Length"),
	FIELD(0xff000000, "Read Data Mask"),
};
static const struct field sector_map_address[] = {
	FIELD(0xffffffff, "Sector Map Configuration Detection Command Address"),
};

const struct dword_fields sector_map_dwords[2] = {
	DW(sector_map_header),
	DW(sector_map_address),
};

void decode_density(uint32_t value, char *out, size_t outlen)
{
	double bits;

	if (value & 0x80000000u) {
		unsigned n = value & 0x7fffffffu;
		if (n < 3) {
			snprintf(out, outlen, "invalid (N=%u)", n);
			return;
		}
		bits = pow(2.0, (double)n);
	} else {
		bits = (double)value + 1.0;
	}

	char buf[64];
	human_size(bits / 8.0, buf, sizeof(buf));
	snprintf(out, outlen, "%s", buf);
}

void decode_erase_size(uint32_t value, char *out, size_t outlen)
{
	if (value == 0) {
		snprintf(out, outlen, "not supported");
		return;
	}

	char buf[64];
	human_size(pow(2.0, (double)value), buf, sizeof(buf));
	snprintf(out, outlen, "%s", buf);
}
