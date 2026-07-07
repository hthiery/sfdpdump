/* Macronix vendor-specific SFDP Parameter Table (id 0xffc2, 4 DWORDs).
 *
 * Layout confirmed against Macronix's "AN-114 SFDP Introduction" application
 * note and the MX25L8006E datasheet (Rev. 1.6), Table 11 "Parameter Table
 * (1): Macronix Flash Parameter Tables". Verified bit-for-bit against the
 * datasheet's sample DWORD values (e.g. DWORD2 = 0x4FF6 decodes to exactly
 * the flag bits documented there). */
#include <stdio.h>

#include "field.h"

#define N_ELEM(a) (sizeof(a) / sizeof((a)[0]))

#define FIELD(m, d) \
	{ .mask = (m), .description = (d), .comments = NULL, .n_comments = 0, .decoder = DEC_NONE }
#define FIELD_C(m, d, c) \
	{ .mask = (m), .description = (d), .comments = (c), .n_comments = N_ELEM(c), .decoder = DEC_NONE }
#define FIELD_D(m, d, dec) \
	{ .mask = (m), .description = (d), .comments = NULL, .n_comments = 0, .decoder = (dec) }

static const char *const comment_support[] = { "not supported", "supported" };
static const char *const comment_lock_type[] = { "Volatile", "Non-Volatile" };
static const char *const comment_lock_default[] = { "protected by default", "unprotected by default" };

/* DWORD 1: supply voltage range, packed-BCD encoded (e.g. 0x2000 = 2.000V). */
static const struct field mxic_dword1[] = {
	FIELD_D(0x0000ffff, "Vcc Supply Maximum Voltage", DEC_BCD_VOLTAGE),
	FIELD_D(0xffff0000, "Vcc Supply Minimum Voltage", DEC_BCD_VOLTAGE),
};

/* DWORD 2: pins, deep power down, software reset, suspend/resume, wrap-around read. */
static const struct field mxic_dword2[] = {
	FIELD_C(0x00000001, "H/W Reset# Pin", comment_support),
	FIELD_C(0x00000002, "H/W Hold# Pin", comment_support),
	FIELD_C(0x00000004, "Deep Power Down Mode", comment_support),
	FIELD_C(0x00000008, "S/W Reset", comment_support),
	FIELD  (0x00000ff0, "S/W Reset Opcode (Reset Enable 66h must precede it)"),
	FIELD_C(0x00001000, "Program Suspend/Resume", comment_support),
	FIELD_C(0x00002000, "Erase Suspend/Resume", comment_support),
	FIELD  (0x00004000, "Reserved"),
	FIELD_C(0x00008000, "Wrap-Around Read Mode", comment_support),
	FIELD  (0x00ff0000, "Wrap-Around Read Mode Opcode"),
	FIELD_D(0xff000000, "Wrap-Around Read Data Length", DEC_BCD_BYTES),
};

/* DWORD 3: individual block lock, secured OTP, read lock, permanent lock. */
static const struct field mxic_dword3[] = {
	FIELD_C(0x00000001, "Individual Block Lock", comment_support),
	FIELD_C(0x00000002, "Individual Block Lock Bit Type", comment_lock_type),
	FIELD  (0x000003fc, "Individual Block Lock Opcode"),
	FIELD_C(0x00000400, "Individual Block Lock Volatile Protect Bit Default State", comment_lock_default),
	FIELD_C(0x00000800, "Secured OTP", comment_support),
	FIELD_C(0x00001000, "Read Lock", comment_support),
	FIELD_C(0x00002000, "Permanent Lock", comment_support),
	FIELD  (0xffffc000, "Reserved"),
};

#define DW(x) { x, N_ELEM(x) }

const struct dword_fields mxic_vendor_dwords[] = {
	DW(mxic_dword1),
	DW(mxic_dword2),
	DW(mxic_dword3),
	/* DWORD 4 is entirely reserved; left undecoded (raw DWORD only). */
};
const size_t mxic_vendor_n_dwords = N_ELEM(mxic_vendor_dwords);

void decode_bcd_voltage(uint32_t value, char *out, size_t outlen)
{
	unsigned n3 = (value >> 12) & 0xf;
	unsigned n2 = (value >> 8) & 0xf;
	unsigned n1 = (value >> 4) & 0xf;
	unsigned n0 = value & 0xf;

	if (n3 > 9 || n2 > 9 || n1 > 9 || n0 > 9 || value == 0xffff) {
		snprintf(out, outlen, "n/a");
		return;
	}

	snprintf(out, outlen, "%u.%u%u%uV", n3, n2, n1, n0);
}

void decode_bcd_bytes(uint32_t value, char *out, size_t outlen)
{
	unsigned tens = (value >> 4) & 0xf;
	unsigned ones = value & 0xf;

	if (tens > 9 || ones > 9 || value == 0xff) {
		snprintf(out, outlen, "n/a");
		return;
	}

	snprintf(out, outlen, "%uB", tens * 10 + ones);
}
