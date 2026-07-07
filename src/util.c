#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "util.h"

void human_size(double bytes, char *out, size_t outlen)
{
	static const char *const units[] = { "B", "KB", "MB", "GB", "TB", "PB", "EB", "ZB", "YB" };
	size_t n_units = sizeof(units) / sizeof(units[0]);

	if (bytes <= 0) {
		snprintf(out, outlen, "0 B");
		return;
	}

	size_t i = (size_t)(log(bytes) / log(1024.0));
	if (i >= n_units)
		i = n_units - 1;

	double scaled = bytes / pow(1024.0, (double)i);
	snprintf(out, outlen, "%.2f %s", scaled, units[i]);
}

int mask_lsb(uint32_t mask)
{
	if (mask == 0)
		return -1;
	int i = 0;
	while (!((mask >> i) & 1u))
		i++;
	return i;
}

int mask_msb(uint32_t mask)
{
	if (mask == 0)
		return -1;
	int i = 31;
	while (!((mask >> i) & 1u))
		i--;
	return i;
}

int read_all(FILE *fp, uint8_t **out_buf, size_t *out_len)
{
	size_t cap = 4096;
	size_t len = 0;
	uint8_t *buf = malloc(cap);
	if (!buf)
		return -1;

	for (;;) {
		if (len == cap) {
			cap *= 2;
			uint8_t *tmp = realloc(buf, cap);
			if (!tmp) {
				free(buf);
				return -1;
			}
			buf = tmp;
		}

		size_t n = fread(buf + len, 1, cap - len, fp);
		len += n;

		if (n == 0) {
			if (ferror(fp)) {
				free(buf);
				return -1;
			}
			break; /* EOF */
		}
	}

	*out_buf = buf;
	*out_len = len;
	return 0;
}
