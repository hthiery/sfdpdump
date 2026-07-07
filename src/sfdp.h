/* SFDP (Serial Flash Discoverable Parameters, JESD216) data structures. */
#ifndef SFDP_H
#define SFDP_H

#include <stdint.h>
#include <stddef.h>

#define SFDP_SIGNATURE      0x50444653u /* "SFDP" as little-endian uint32 */
#define SFDP_HEADER_SIZE    8
#define SFDP_PARAM_HDR_SIZE 8

#define SFDP_PARAM_ID_BASIC_FLASH   0xff00u /* Basic Flash Parameter Table */
#define SFDP_PARAM_ID_SECTOR_MAP    0xff81u /* Sector Map Parameter Table */
#define SFDP_PARAM_ID_4B_ADDR_INSTR 0xff84u /* 4-Byte Address Instruction Table */
#define SFDP_PARAM_ID_MXIC_VENDOR   0xffc2u /* Macronix vendor Parameter Table (1) */

struct sfdp_header {
	uint32_t signature;
	uint8_t  minor_rev;
	uint8_t  major_rev;
	uint8_t  nph;   /* number of parameter headers, minus 1 */
	uint8_t  access_protocol;
};

struct sfdp_param_header {
	uint16_t id;
	uint8_t  minor_rev;
	uint8_t  major_rev;
	uint8_t  length_dwords;
	uint32_t table_pointer; /* byte offset into the SFDP blob */
};

struct sfdp_table {
	struct sfdp_param_header hdr;
	const uint8_t *data; /* points into the original buffer */
	size_t len;          /* length in bytes */
};

struct sfdp {
	struct sfdp_header header;
	struct sfdp_param_header *param_headers;
	size_t n_param_headers;
	const uint8_t *raw;
	size_t raw_len;
};

/* Parses raw SFDP data in-place (buf is retained by reference, not copied).
 * Returns 0 on success, -1 on error (with a message printed to stderr). */
int sfdp_parse(struct sfdp *sfdp, const uint8_t *buf, size_t len);
void sfdp_free(struct sfdp *sfdp);

/* Extracts the raw bytes of a parameter table described by hdr from sfdp.
 * Returns 0 on success, -1 if the table falls outside the buffer bounds. */
int sfdp_get_table(const struct sfdp *sfdp, const struct sfdp_param_header *hdr,
		    struct sfdp_table *table);

/* Writes a human-readable name for a parameter table ID into out. Genuine
 * JEDEC-standard IDs (MSB 0xFF with a JESD216-assigned LSB) get their JEDEC
 * name; anything else is a manufacturer-specific table, named after the
 * manufacturer if it's one we recognize (see sfdp_vendor.c). */
void sfdp_param_name(uint16_t id, char *out, size_t outlen);

/* True if id is one of the tables JESD216 itself defines (not vendor-specific). */
int sfdp_param_is_jedec_standard(uint16_t id);

static inline uint32_t sfdp_dword_at(const uint8_t *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
	       ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

#endif /* SFDP_H */
