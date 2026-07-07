#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sfdp.h"
#include "decode.h"
#include "output.h"
#include "discover.h"
#include "util.h"

#define SFDPDUMP_VERSION "1.0.0"

static void usage(const char *prog, FILE *out)
{
	fprintf(out,
		"Usage: %s [OPTIONS] [FILE]\n"
		"\n"
		"Decode SFDP (Serial Flash Discoverable Parameters, JESD216) data.\n"
		"\n"
		"  FILE                   raw SFDP dump to read (same as -f FILE); use '-' for stdin\n"
		"\n"
		"Options:\n"
		"  -f, --file FILE        read a raw SFDP dump from FILE\n"
		"  -d, --debugfs[=NAME]   read SFDP data from a debugfs/sysfs source;\n"
		"                         selects NAME if there are several, or the\n"
		"                         only one found if NAME is omitted\n"
		"  -l, --list             list available debugfs/sysfs SFDP sources and exit\n"
		"  -j, --json             output JSON instead of human-readable text\n"
		"  -o, --output FILE      write output to FILE instead of stdout\n"
		"  -h, --help             show this help and exit\n"
		"  -V, --version          show version and exit\n",
		prog);
}

static void list_sources(void)
{
	size_t n = 0;
	struct sfdp_source *sources = sfdp_discover_sources(&n);

	if (n == 0) {
		printf("No SFDP sources found under:\n"
		       "  /sys/kernel/debug/spi-nor/*/sfdp\n"
		       "  /sys/bus/spi/devices/*/spi-nor/sfdp\n");
	} else {
		for (size_t i = 0; i < n; i++)
			printf("%-24s %s\n", sources[i].name, sources[i].path);
	}

	sfdp_sources_free(sources, n);
}

/* Resolves --debugfs[=NAME] to a single source path, printing a helpful
 * error (with candidates) if the selection is ambiguous or not found.
 * Returns a malloc'd path on success, or NULL on error. */
static char *resolve_debugfs_source(const char *name)
{
	size_t n = 0;
	struct sfdp_source *sources = sfdp_discover_sources(&n);

	if (n == 0) {
		fprintf(stderr, "error: no SFDP sources found under debugfs/sysfs (checked "
				"/sys/kernel/debug/spi-nor/*/sfdp and "
				"/sys/bus/spi/devices/*/spi-nor/sfdp)\n");
		sfdp_sources_free(sources, n);
		return NULL;
	}

	size_t n_match = 0;
	size_t match_idx = 0;
	for (size_t i = 0; i < n; i++) {
		if (!name || strstr(sources[i].name, name) != NULL) {
			n_match++;
			match_idx = i;
		}
	}

	char *result = NULL;
	if (n_match == 1) {
		result = strdup(sources[match_idx].path);
	} else if (n_match == 0) {
		fprintf(stderr, "error: no SFDP source matches '%s'. Available sources:\n", name);
		for (size_t i = 0; i < n; i++)
			fprintf(stderr, "  %-24s %s\n", sources[i].name, sources[i].path);
	} else {
		fprintf(stderr, "error: multiple SFDP sources found, pick one with --debugfs=NAME:\n");
		for (size_t i = 0; i < n; i++) {
			if (!name || strstr(sources[i].name, name) != NULL)
				fprintf(stderr, "  %-24s %s\n", sources[i].name, sources[i].path);
		}
	}

	sfdp_sources_free(sources, n);
	return result;
}

int main(int argc, char **argv)
{
	static const struct option long_opts[] = {
		{ "file",     required_argument, NULL, 'f' },
		{ "debugfs",  optional_argument, NULL, 'd' },
		{ "list",     no_argument,       NULL, 'l' },
		{ "json",     no_argument,       NULL, 'j' },
		{ "output",   required_argument, NULL, 'o' },
		{ "help",     no_argument,       NULL, 'h' },
		{ "version",  no_argument,       NULL, 'V' },
		{ NULL, 0, NULL, 0 },
	};

	const char *file_arg = NULL;
	const char *output_arg = NULL;
	int debugfs_mode = 0;
	const char *debugfs_name = NULL;
	int json_mode = 0;
	int list_mode = 0;

	int opt;
	/* Leading ':' avoids getopt's own "missing argument" message so we can
	 * word it consistently; leading '-' disabled since we don't reorder. */
	while ((opt = getopt_long(argc, argv, "f:d::ljo:hV", long_opts, NULL)) != -1) {
		switch (opt) {
		case 'f':
			file_arg = optarg;
			break;
		case 'd':
			debugfs_mode = 1;
			debugfs_name = optarg;
			break;
		case 'l':
			list_mode = 1;
			break;
		case 'j':
			json_mode = 1;
			break;
		case 'o':
			output_arg = optarg;
			break;
		case 'h':
			usage(argv[0], stdout);
			return EXIT_SUCCESS;
		case 'V':
			printf("sfdpdump %s\n", SFDPDUMP_VERSION);
			return EXIT_SUCCESS;
		default:
			usage(argv[0], stderr);
			return EXIT_FAILURE;
		}
	}

	if (list_mode) {
		list_sources();
		return EXIT_SUCCESS;
	}

	if (optind < argc && !file_arg)
		file_arg = argv[optind];

	if (!file_arg && !debugfs_mode) {
		fprintf(stderr, "error: specify a FILE, -f/--file, or -d/--debugfs\n\n");
		usage(argv[0], stderr);
		return EXIT_FAILURE;
	}
	if (file_arg && debugfs_mode) {
		fprintf(stderr, "error: -f/--file and -d/--debugfs are mutually exclusive\n");
		return EXIT_FAILURE;
	}

	char *resolved_debugfs_path = NULL;
	const char *input_path = file_arg;
	if (debugfs_mode) {
		resolved_debugfs_path = resolve_debugfs_source(debugfs_name);
		if (!resolved_debugfs_path)
			return EXIT_FAILURE;
		input_path = resolved_debugfs_path;
	}

	FILE *in = (strcmp(input_path, "-") == 0) ? stdin : fopen(input_path, "rb");
	if (!in) {
		fprintf(stderr, "error: cannot open '%s': %s\n", input_path, strerror(errno));
		free(resolved_debugfs_path);
		return EXIT_FAILURE;
	}

	uint8_t *buf = NULL;
	size_t len = 0;
	int rc = read_all(in, &buf, &len);
	if (in != stdin)
		fclose(in);
	free(resolved_debugfs_path);

	if (rc != 0) {
		fprintf(stderr, "error: failed to read '%s'\n", input_path);
		return EXIT_FAILURE;
	}

	struct sfdp sfdp;
	if (sfdp_parse(&sfdp, buf, len) != 0) {
		free(buf);
		return EXIT_FAILURE;
	}

	size_t n_tables = sfdp.n_param_headers;
	struct decoded_table *tables = calloc(n_tables, sizeof(*tables));
	if (!tables) {
		fprintf(stderr, "error: out of memory\n");
		sfdp_free(&sfdp);
		free(buf);
		return EXIT_FAILURE;
	}

	size_t n_decoded = 0;
	for (size_t i = 0; i < sfdp.n_param_headers; i++) {
		struct sfdp_table raw_table;
		if (sfdp_get_table(&sfdp, &sfdp.param_headers[i], &raw_table) != 0)
			continue;
		if (decode_table(&raw_table, &tables[n_decoded]) != 0) {
			fprintf(stderr, "error: out of memory decoding table 0x%04x\n",
				sfdp.param_headers[i].id);
			continue;
		}
		n_decoded++;
	}

	FILE *out = stdout;
	if (output_arg) {
		out = fopen(output_arg, "w");
		if (!out) {
			fprintf(stderr, "error: cannot open '%s' for writing: %s\n", output_arg,
				strerror(errno));
			out = stdout;
			output_arg = NULL;
		}
	}

	if (json_mode)
		output_json(out, &sfdp, tables, n_decoded);
	else
		output_text(out, &sfdp, tables, n_decoded);

	if (output_arg)
		fclose(out);

	for (size_t i = 0; i < n_decoded; i++)
		decoded_table_free(&tables[i]);
	free(tables);
	sfdp_free(&sfdp);
	free(buf);

	return EXIT_SUCCESS;
}
