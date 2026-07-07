#ifndef DECODE_H
#define DECODE_H

#include <stdint.h>
#include <stddef.h>

#include "sfdp.h"

struct decoded_field {
	uint32_t mask;
	int msb;
	int lsb;
	const char *description;
	uint32_t value;
	char text[80]; /* decoded comment/value, empty string if none */
};

struct decoded_dword {
	unsigned index; /* 1-based */
	uint32_t raw;
	struct decoded_field *fields; /* NULL if this table/dword isn't decoded */
	size_t n_fields;
};

struct decoded_table {
	struct sfdp_param_header hdr;
	char name[96];
	struct decoded_dword *dwords;
	size_t n_dwords;
};

/* Decodes a raw parameter table into a struct decoded_table. Tables with a
 * known layout (Basic Flash Parameter Table, Sector Map Parameter Table) get
 * per-field decoding; anything else is kept as raw DWORDs. Returns 0 on
 * success, -1 on allocation failure. */
int decode_table(const struct sfdp_table *table, struct decoded_table *out);
void decoded_table_free(struct decoded_table *table);

#endif /* DECODE_H */
