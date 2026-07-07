#ifndef DISCOVER_H
#define DISCOVER_H

#include <stddef.h>

struct sfdp_source {
	char *name; /* device name, e.g. "spi0.0" */
	char *path; /* full path to the sfdp attribute */
};

/* Scans the well-known debugfs/sysfs locations that expose a flash chip's raw
 * SFDP table:
 *   /sys/kernel/debug/spi-nor/<dev>/sfdp   (debugfs, if the kernel exposes it)
 *   /sys/bus/spi/devices/<dev>/spi-nor/sfdp (sysfs binary attribute, 5.14+)
 *
 * Returns a malloc'd array of *out_n sources (caller frees with
 * sfdp_sources_free), or NULL with *out_n == 0 if none were found. */
struct sfdp_source *sfdp_discover_sources(size_t *out_n);
void sfdp_sources_free(struct sfdp_source *sources, size_t n);

#endif /* DISCOVER_H */
