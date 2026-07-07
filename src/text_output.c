#include <stdio.h>

#include "output.h"

void output_text(FILE *out, const struct sfdp *sfdp, const struct decoded_table *tables,
		  size_t n_tables)
{
	fprintf(out, "SFDP Header\n");
	fprintf(out, "  Signature:              SFDP (0x%08x)\n", sfdp->header.signature);
	fprintf(out, "  SFDP Revision:          %u.%u\n", sfdp->header.major_rev,
		sfdp->header.minor_rev);
	fprintf(out, "  Number of Parameter Headers: %zu\n", sfdp->n_param_headers);
	fprintf(out, "  Access Protocol:        0x%02x\n", sfdp->header.access_protocol);
	fprintf(out, "\n");

	fprintf(out, "Parameter Headers\n");
	for (size_t i = 0; i < sfdp->n_param_headers; i++) {
		const struct sfdp_param_header *ph = &sfdp->param_headers[i];
		char name[96];
		sfdp_param_name(ph->id, name, sizeof(name));
		fprintf(out, "  [%zu] id=0x%04x (%s), rev %u.%u, %u bytes @ offset 0x%x\n", i,
			ph->id, name, ph->major_rev, ph->minor_rev,
			ph->length_dwords * 4, ph->table_pointer);
	}
	fprintf(out, "\n");

	for (size_t t = 0; t < n_tables; t++) {
		const struct decoded_table *tbl = &tables[t];

		fprintf(out, "Parameter Table: %s (id 0x%04x, rev %u.%u, %zu bytes @ 0x%x)\n",
			tbl->name, tbl->hdr.id, tbl->hdr.major_rev, tbl->hdr.minor_rev,
			tbl->n_dwords * 4, tbl->hdr.table_pointer);

		for (size_t d = 0; d < tbl->n_dwords; d++) {
			const struct decoded_dword *dw = &tbl->dwords[d];

			fprintf(out, "  DWORD %2u: 0x%08x\n", dw->index, dw->raw);

			if (dw->n_fields == 0) {
				fprintf(out, "    (not decoded, raw DWORD only)\n");
				continue;
			}

			for (size_t f = 0; f < dw->n_fields; f++) {
				const struct decoded_field *df = &dw->fields[f];

				fprintf(out, "    [%2d:%2d] %-58s = 0x%-8x", df->msb, df->lsb,
					df->description, df->value);
				if (df->text[0] != '\0')
					fprintf(out, " (%s)", df->text);
				fprintf(out, "\n");
			}
		}
		fprintf(out, "\n");
	}
}
