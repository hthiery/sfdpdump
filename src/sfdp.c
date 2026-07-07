#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sfdp.h"

int sfdp_parse(struct sfdp *sfdp, const uint8_t *buf, size_t len)
{
	memset(sfdp, 0, sizeof(*sfdp));

	if (len < SFDP_HEADER_SIZE) {
		fprintf(stderr, "error: input too small to contain an SFDP header (%zu bytes)\n", len);
		return -1;
	}

	uint32_t signature = sfdp_dword_at(buf);
	if (signature != SFDP_SIGNATURE) {
		fprintf(stderr, "error: bad SFDP signature 0x%08x (expected 0x%08x)\n",
			signature, SFDP_SIGNATURE);
		return -1;
	}

	sfdp->raw = buf;
	sfdp->raw_len = len;

	sfdp->header.signature = signature;
	sfdp->header.minor_rev = buf[4];
	sfdp->header.major_rev = buf[5];
	sfdp->header.nph = buf[6];
	sfdp->header.access_protocol = buf[7];

	size_t n = (size_t)sfdp->header.nph + 1;
	size_t need = SFDP_HEADER_SIZE + n * SFDP_PARAM_HDR_SIZE;
	if (need > len) {
		fprintf(stderr,
			"error: truncated input, need %zu bytes for %zu parameter header(s), have %zu\n",
			need, n, len);
		return -1;
	}

	sfdp->param_headers = calloc(n, sizeof(*sfdp->param_headers));
	if (!sfdp->param_headers) {
		fprintf(stderr, "error: out of memory\n");
		return -1;
	}
	sfdp->n_param_headers = n;

	for (size_t i = 0; i < n; i++) {
		const uint8_t *p = buf + SFDP_HEADER_SIZE + i * SFDP_PARAM_HDR_SIZE;
		struct sfdp_param_header *ph = &sfdp->param_headers[i];

		ph->id = (uint16_t)p[0] | ((uint16_t)p[7] << 8);
		ph->minor_rev = p[1];
		ph->major_rev = p[2];
		ph->length_dwords = p[3];
		ph->table_pointer = (uint32_t)p[4] | ((uint32_t)p[5] << 8) | ((uint32_t)p[6] << 16);
	}

	return 0;
}

void sfdp_free(struct sfdp *sfdp)
{
	if (!sfdp)
		return;
	free(sfdp->param_headers);
	sfdp->param_headers = NULL;
	sfdp->n_param_headers = 0;
}

int sfdp_get_table(const struct sfdp *sfdp, const struct sfdp_param_header *hdr,
		    struct sfdp_table *table)
{
	size_t len = (size_t)hdr->length_dwords * 4;
	size_t start = hdr->table_pointer;

	if (start + len > sfdp->raw_len || start + len < start) {
		fprintf(stderr,
			"warning: table 0x%04x at offset 0x%x (%zu bytes) exceeds input bounds\n",
			hdr->id, hdr->table_pointer, len);
		return -1;
	}

	table->hdr = *hdr;
	table->data = sfdp->raw + start;
	table->len = len;
	return 0;
}
