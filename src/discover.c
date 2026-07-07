#include <glob.h>
#include <stdlib.h>
#include <string.h>

#include "discover.h"

static const char *const patterns[] = {
	"/sys/kernel/debug/spi-nor/*/sfdp",
	"/sys/bus/spi/devices/*/spi-nor/sfdp",
};

/* Minimal reimplementation to avoid relying on POSIX dirname()'s in-place
 * semantics/undefined behavior on string literals. */
static char *dirname_dup(char *path)
{
	char *slash = strrchr(path, '/');
	if (!slash)
		return strdup(".");
	*slash = '\0';

	char *slash2 = strrchr(path, '/');
	const char *base = slash2 ? slash2 + 1 : path;

	/* If the immediate parent directory is "spi-nor" (sysfs layout), the
	 * device name is one level further up. */
	if (slash2 && strcmp(base, "spi-nor") == 0) {
		*slash2 = '\0';
		char *slash3 = strrchr(path, '/');
		base = slash3 ? slash3 + 1 : path;
	}

	return strdup(base);
}

/* Derives the device name from a matched path: the directory component
 * directly containing the sfdp file for the debugfs layout, or its parent
 * for the sysfs layout (.../<dev>/spi-nor/sfdp). */
static char *device_name_from_path(const char *path)
{
	char *copy = strdup(path);
	if (!copy)
		return NULL;

	char *dir = dirname_dup(copy);
	free(copy);
	return dir;
}

struct sfdp_source *sfdp_discover_sources(size_t *out_n)
{
	glob_t g;
	memset(&g, 0, sizeof(g));
	int flags = 0;

	for (size_t i = 0; i < sizeof(patterns) / sizeof(patterns[0]); i++) {
		int rc = glob(patterns[i], flags, NULL, &g);
		if (rc != 0 && rc != GLOB_NOMATCH) {
			globfree(&g);
			*out_n = 0;
			return NULL;
		}
		flags = GLOB_APPEND;
	}

	size_t n = g.gl_pathc;
	if (n == 0) {
		globfree(&g);
		*out_n = 0;
		return NULL;
	}

	struct sfdp_source *sources = calloc(n, sizeof(*sources));
	if (!sources) {
		globfree(&g);
		*out_n = 0;
		return NULL;
	}

	for (size_t i = 0; i < n; i++) {
		sources[i].path = strdup(g.gl_pathv[i]);
		sources[i].name = device_name_from_path(g.gl_pathv[i]);
	}

	globfree(&g);
	*out_n = n;
	return sources;
}

void sfdp_sources_free(struct sfdp_source *sources, size_t n)
{
	if (!sources)
		return;
	for (size_t i = 0; i < n; i++) {
		free(sources[i].name);
		free(sources[i].path);
	}
	free(sources);
}
