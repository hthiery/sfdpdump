#include <stdio.h>

#include "output.h"

static void json_string(FILE *out, const char *s)
{
	fputc('"', out);
	for (; *s; s++) {
		unsigned char c = (unsigned char)*s;
		switch (c) {
		case '"':  fputs("\\\"", out); break;
		case '\\': fputs("\\\\", out); break;
		case '\n': fputs("\\n", out); break;
		case '\t': fputs("\\t", out); break;
		default:
			if (c < 0x20)
				fprintf(out, "\\u%04x", c);
			else
				fputc(c, out);
		}
	}
	fputc('"', out);
}

void output_json(FILE *out, const struct sfdp *sfdp, const struct decoded_table *tables,
		  size_t n_tables)
{
	fprintf(out, "{\n");

	fprintf(out, "  \"header\": {\n");
	fprintf(out, "    \"signature\": \"SFDP\",\n");
	fprintf(out, "    \"major_revision\": %u,\n", sfdp->header.major_rev);
	fprintf(out, "    \"minor_revision\": %u,\n", sfdp->header.minor_rev);
	fprintf(out, "    \"num_parameter_headers\": %zu,\n", sfdp->n_param_headers);
	fprintf(out, "    \"access_protocol\": %u\n", sfdp->header.access_protocol);
	fprintf(out, "  },\n");

	fprintf(out, "  \"parameter_headers\": [\n");
	for (size_t i = 0; i < sfdp->n_param_headers; i++) {
		const struct sfdp_param_header *ph = &sfdp->param_headers[i];

		char name[96];
		sfdp_param_name(ph->id, name, sizeof(name));

		fprintf(out, "    {\n");
		fprintf(out, "      \"id\": \"0x%04x\",\n", ph->id);
		fprintf(out, "      \"name\": ");
		json_string(out, name);
		fprintf(out, ",\n");
		fprintf(out, "      \"jedec_standard\": %s,\n",
			sfdp_param_is_jedec_standard(ph->id) ? "true" : "false");
		fprintf(out, "      \"major_revision\": %u,\n", ph->major_rev);
		fprintf(out, "      \"minor_revision\": %u,\n", ph->minor_rev);
		fprintf(out, "      \"length_bytes\": %u,\n", ph->length_dwords * 4);
		fprintf(out, "      \"table_pointer\": %u\n", ph->table_pointer);
		fprintf(out, "    }%s\n", (i + 1 < sfdp->n_param_headers) ? "," : "");
	}
	fprintf(out, "  ],\n");

	fprintf(out, "  \"tables\": [\n");
	for (size_t t = 0; t < n_tables; t++) {
		const struct decoded_table *tbl = &tables[t];

		fprintf(out, "    {\n");
		fprintf(out, "      \"id\": \"0x%04x\",\n", tbl->hdr.id);
		fprintf(out, "      \"name\": ");
		json_string(out, tbl->name);
		fprintf(out, ",\n");
		fprintf(out, "      \"table_pointer\": %u,\n", tbl->hdr.table_pointer);
		fprintf(out, "      \"dwords\": [\n");

		for (size_t d = 0; d < tbl->n_dwords; d++) {
			const struct decoded_dword *dw = &tbl->dwords[d];

			fprintf(out, "        {\n");
			fprintf(out, "          \"index\": %u,\n", dw->index);
			fprintf(out, "          \"raw\": \"0x%08x\",\n", dw->raw);
			fprintf(out, "          \"fields\": [\n");

			for (size_t f = 0; f < dw->n_fields; f++) {
				const struct decoded_field *df = &dw->fields[f];

				fprintf(out, "            {\n");
				fprintf(out, "              \"bits\": \"%d:%d\",\n", df->msb, df->lsb);
				fprintf(out, "              \"mask\": \"0x%08x\",\n", df->mask);
				fprintf(out, "              \"description\": ");
				json_string(out, df->description);
				fprintf(out, ",\n");
				fprintf(out, "              \"value\": %u,\n", df->value);
				fprintf(out, "              \"comment\": ");
				json_string(out, df->text);
				fprintf(out, "\n");
				fprintf(out, "            }%s\n", (f + 1 < dw->n_fields) ? "," : "");
			}

			fprintf(out, "          ]\n");
			fprintf(out, "        }%s\n", (d + 1 < tbl->n_dwords) ? "," : "");
		}

		fprintf(out, "      ]\n");
		fprintf(out, "    }%s\n", (t + 1 < n_tables) ? "," : "");
	}
	fprintf(out, "  ]\n");

	fprintf(out, "}\n");
}
