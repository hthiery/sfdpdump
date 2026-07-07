#ifndef UTIL_H
#define UTIL_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

/* Formats a byte count as a human readable string ("128.0 MB", "4.0 KB", ...),
 * matching the classic 1024-based binary units. */
void human_size(double bytes, char *out, size_t outlen);

/* Index (from LSB) of the lowest/highest set bit of mask, or -1 if mask == 0. */
int mask_lsb(uint32_t mask);
int mask_msb(uint32_t mask);

/* Reads an entire file (regular file, debugfs/sysfs attribute, or pipe) into
 * a newly malloc'd buffer. Sysfs/debugfs attributes often report a size of 0
 * via stat(), so this always reads incrementally rather than trusting size.
 * Returns 0 on success (caller owns *out_buf) or -1 on error. */
int read_all(FILE *fp, uint8_t **out_buf, size_t *out_len);

#endif /* UTIL_H */
