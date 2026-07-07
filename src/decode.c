#include <stdlib.h>
#include <string.h>

#include "decode.h"
#include "field.h"
#include "util.h"

static const struct dword_fields *lookup_pattern(uint16_t param_id, size_t dword_index)
{
	if (param_id == SFDP_PARAM_ID_BASIC_FLASH) {
		if (dword_index < bfpt_n_dwords)
			return &bfpt_dwords[dword_index];
		return NULL;
	}

	if (param_id == SFDP_PARAM_ID_SECTOR_MAP)
		return &sector_map_dwords[dword_index % 2];

	if (param_id == SFDP_PARAM_ID_MXIC_VENDOR) {
		if (dword_index < mxic_vendor_n_dwords)
			return &mxic_vendor_dwords[dword_index];
		return NULL;
	}

	return NULL;
}

static int decode_dword_fields(uint32_t raw, const struct dword_fields *pattern,
				struct decoded_dword *dw)
{
	dw->fields = calloc(pattern->n_fields, sizeof(*dw->fields));
	if (!dw->fields)
		return -1;
	dw->n_fields = pattern->n_fields;

	for (size_t i = 0; i < pattern->n_fields; i++) {
		const struct field *f = &pattern->fields[i];
		struct decoded_field *df = &dw->fields[i];

		int lsb = mask_lsb(f->mask);
		int msb = mask_msb(f->mask);
		uint32_t value = (lsb < 0) ? 0 : (raw & f->mask) >> lsb;

		df->mask = f->mask;
		df->msb = msb;
		df->lsb = lsb < 0 ? 0 : lsb;
		df->description = f->description;
		df->value = value;

		switch (f->decoder) {
		case DEC_DENSITY:
			decode_density(value, df->text, sizeof(df->text));
			break;
		case DEC_ERASE_SIZE:
			decode_erase_size(value, df->text, sizeof(df->text));
			break;
		case DEC_BCD_VOLTAGE:
			decode_bcd_voltage(value, df->text, sizeof(df->text));
			break;
		case DEC_BCD_BYTES:
			decode_bcd_bytes(value, df->text, sizeof(df->text));
			break;
		case DEC_NONE:
		default:
			if (f->comments && value < f->n_comments)
				snprintf(df->text, sizeof(df->text), "%s", f->comments[value]);
			else
				df->text[0] = '\0';
			break;
		}
	}

	return 0;
}

int decode_table(const struct sfdp_table *table, struct decoded_table *out)
{
	memset(out, 0, sizeof(*out));
	out->hdr = table->hdr;
	sfdp_param_name(table->hdr.id, out->name, sizeof(out->name));

	size_t n = table->len / 4;
	if (n == 0)
		return 0;

	out->dwords = calloc(n, sizeof(*out->dwords));
	if (!out->dwords)
		return -1;
	out->n_dwords = n;

	for (size_t i = 0; i < n; i++) {
		uint32_t raw = sfdp_dword_at(table->data + i * 4);
		struct decoded_dword *dw = &out->dwords[i];

		dw->index = (unsigned)i + 1;
		dw->raw = raw;

		const struct dword_fields *pattern = lookup_pattern(table->hdr.id, i);
		if (!pattern || pattern->n_fields == 0)
			continue;

		if (decode_dword_fields(raw, pattern, dw) != 0) {
			decoded_table_free(out);
			return -1;
		}
	}

	return 0;
}

void decoded_table_free(struct decoded_table *table)
{
	if (!table)
		return;
	for (size_t i = 0; i < table->n_dwords; i++)
		free(table->dwords[i].fields);
	free(table->dwords);
	table->dwords = NULL;
	table->n_dwords = 0;
}
