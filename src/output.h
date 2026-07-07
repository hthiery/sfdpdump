#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdio.h>

#include "sfdp.h"
#include "decode.h"

void output_text(FILE *out, const struct sfdp *sfdp, const struct decoded_table *tables,
		  size_t n_tables);
void output_json(FILE *out, const struct sfdp *sfdp, const struct decoded_table *tables,
		  size_t n_tables);

#endif /* OUTPUT_H */
