/* Declarative bit-field descriptions for SFDP parameter table DWORDs,
 * modeled after the JESD216 field tables (see JEDEC JESD216 rev D). */
#ifndef FIELD_H
#define FIELD_H

#include <stdint.h>
#include <stddef.h>

enum field_decoder {
	DEC_NONE = 0,	  /* plain numeric value, optionally with a comment table */
	DEC_DENSITY,	  /* Flash Memory Density (BFPT DWORD 2) */
	DEC_ERASE_SIZE,	  /* Erase Type Size, encoded as log2(bytes) (BFPT DWORD 7/9) */
	DEC_BCD_VOLTAGE,  /* 16-bit packed-BCD voltage, e.g. 0x2000 -> "2.000V" (Macronix vendor table) */
	DEC_BCD_BYTES,	  /* 8-bit packed-BCD byte count, e.g. 0x16 -> "16B" (Macronix vendor table) */
};

struct field {
	uint32_t mask;
	const char *description;
	const char *const *comments; /* indexed by field value, or NULL */
	size_t n_comments;
	enum field_decoder decoder;
};

struct dword_fields {
	const struct field *fields;
	size_t n_fields;
};

/* Basic Flash Parameter Table (SFDP id 0xff00): one entry per DWORD, in order. */
extern const struct dword_fields bfpt_dwords[];
extern const size_t bfpt_n_dwords;

/* Sector Map Parameter Table (SFDP id 0xff81): descriptor header / address
 * DWORD pairs, repeating for as many map descriptors as the table holds.
 * Index into this array with (dword_index % 2). */
extern const struct dword_fields sector_map_dwords[2];

/* Macronix vendor Parameter Table (SFDP id 0xffc2, 4 DWORDs): voltage range,
 * reset/hold pins, deep power down, suspend/resume, wrap-around read, block
 * lock/OTP. Layout confirmed against Macronix AN-114 and the MX25L8006E
 * datasheet's "Parameter Table (1)". */
extern const struct dword_fields mxic_vendor_dwords[];
extern const size_t mxic_vendor_n_dwords;

void decode_density(uint32_t value, char *out, size_t outlen);
void decode_erase_size(uint32_t value, char *out, size_t outlen);
void decode_bcd_voltage(uint32_t value, char *out, size_t outlen);
void decode_bcd_bytes(uint32_t value, char *out, size_t outlen);

#endif /* FIELD_H */
