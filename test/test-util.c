/***
 * Copyright 2026 HAProxy Technologies, Miroslav Zagorac <mzagorac@haproxy.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "test-util.h"


static struct otelc_ctx    **registered_ctx    = NULL;
static struct otelc_tracer **registered_tracer = NULL;
static struct otelc_meter  **registered_meter  = NULL;
static struct otelc_logger **registered_logger = NULL;
static const char           *ctx_name          = DEFAULT_CTX_NAME;

int tests_run = 0, tests_passed = 0, tests_failed = 0, tests_skipped = 0;


/***
 * NAME
 *   test_report - reports a test result
 *
 * SYNOPSIS
 *   void test_report(const char *name, int result)
 *
 * ARGUMENTS
 *   name   - name of the test
 *   result - TEST_PASS or TEST_FAIL
 *
 * DESCRIPTION
 *   Reports the result of a test and updates the global counters.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_report(const char *name, int result)
{
	tests_run++;

	if (result == TEST_PASS) {
		tests_passed++;
		OTELC_LOG(stdout, "  PASS: %s", name);
	} else {
		tests_failed++;
		OTELC_LOG(stderr, "  FAIL: %s", name);
	}
}


/***
 * NAME
 *   test_skip - reports a test that cannot run in this build
 *
 * SYNOPSIS
 *   void test_skip(const char *name, const char *reason)
 *
 * ARGUMENTS
 *   name   - name of the test
 *   reason - why the test cannot run
 *
 * DESCRIPTION
 *   Reports a test that is left out because the build lacks something it
 *   needs, such as an exporter, and counts it as skipped rather than as
 *   passed or failed.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_skip(const char *name, const char *reason)
{
	tests_run++;
	tests_skipped++;

	OTELC_LOG(stdout, "  SKIP: %s (%s)", name, reason);
}


/***
 * NAME
 *   test_sdk_version_ge - checks the SDK version used to build the tests
 *
 * SYNOPSIS
 *   bool test_sdk_version_ge(unsigned int major, unsigned int minor)
 *
 * ARGUMENTS
 *   major - minimum SDK major version
 *   minor - minimum SDK minor version within that major version
 *
 * DESCRIPTION
 *   Reads the SDK version recorded at build time so C tests can skip features
 *   that their SDK does not support without including the SDK's C++ headers.
 *
 * RETURN VALUE
 *   Returns true if the SDK version is at least major.minor, otherwise false.
 */
bool test_sdk_version_ge(unsigned int major, unsigned int minor)
{
	unsigned int sdk_major, sdk_minor;
	bool         retval;

	retval = ((sscanf(OTELCPP_VERSION, "%u.%u", &sdk_major, &sdk_minor) == 2) &&
	          ((sdk_major > major) || ((sdk_major == major) && (sdk_minor >= minor))));

	return retval;
}


/***
 * NAME
 *   test_usage - prints the program usage information
 *
 * SYNOPSIS
 *   void test_usage(const char *program_name)
 *
 * ARGUMENTS
 *   program_name - name of the program executable
 *
 * DESCRIPTION
 *   Outputs the command-line usage summary to the standard output.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_usage(const char *program_name)
{
	(void)printf("\nUsage: %s [OPTION]...\n\n", program_name);
	(void)printf("Options are:\n");
	(void)printf("  -c, --config=FILE   OpenTelemetry configuration file (default: %s).\n", DEFAULT_CFG_FILE);
	(void)printf("  -h, --help          Show this text.\n");
	(void)printf("  -n, --name=NAME     Context name used for signal lookup (default: %s).\n", DEFAULT_CTX_NAME);
	(void)printf("  -V, --version       Show program version.\n\n");
}


/***
 * NAME
 *   test_init - initializes the test environment and parses arguments
 *
 * SYNOPSIS
 *   int test_init(int argc, char **argv, const char *banner, const char **cfg_file)
 *
 * ARGUMENTS
 *   argc     - number of command-line arguments
 *   argv     - array of command-line argument strings
 *   banner   - test suite name for the header banner
 *   cfg_file - pointer to store the resolved configuration file path
 *
 * DESCRIPTION
 *   Verifies first that the library and the header files carry the
 *   same version and returns EX_SOFTWARE on a mismatch.  Then parses
 *   command-line options (-c, -h, -n, -V), resolves the YAML
 *   configuration file path relative to the binary location, verifies
 *   the file exists, prints the banner, and initializes the
 *   OpenTelemetry runtime.  If -h or -V is given, the corresponding
 *   output is produced and a non-negative exit code is returned; an
 *   unknown option prints the usage and returns EX_USAGE.
 *
 * RETURN VALUE
 *   Returns -1 on success (caller should continue), or a non-negative
 *   exit code if the program should terminate immediately.
 */
int test_init(int argc, char **argv, const char *banner, const char **cfg_file)
{
	static const struct option longopts[] = {
		{ "config",  required_argument, NULL, 'c' },
		{ "help",    no_argument,       NULL, 'h' },
		{ "name",    required_argument, NULL, 'n' },
		{ "version", no_argument,       NULL, 'V' },
		{ NULL,      0,                 NULL, 0   }
	};
	static char  cfg_path[PATH_MAX];
	const char  *cfg = DEFAULT_CFG_FILE;
	int          c;

	if (!OTELC_IS_VALID_VERSION()) {
		OTELC_LOG(stderr, "ERROR: OpenTelemetry C Wrapper version mismatch: library (%s) does not match header files (%s).  Please ensure both are the same version.", otelc_version(), OTELC_VERSION);

		return EX_SOFTWARE;
	}

	(void)setvbuf(stdout, NULL, _IOLBF, 0);
	(void)setvbuf(stderr, NULL, _IOLBF, 0);

	while ((c = getopt_long(argc, argv, "c:hn:V", longopts, NULL)) != EOF) {
		if (c == 'c') {
			cfg = optarg;
		}
		else if (c == 'h') {
			test_usage(basename(argv[0]));

			return EX_OK;
		}
		else if (c == 'n') {
			ctx_name = optarg;
		}
		else if (c == 'V') {
			(void)printf("%s v%s\n", basename(argv[0]), OTELC_PACKAGE_VERSION);

			return EX_OK;
		}
		else {
			test_usage(basename(argv[0]));

			return EX_USAGE;
		}
	}

	/***
	 * Resolve the config file path relative to the binary location,
	 * since the binary ends up in test/.libs during the build.
	 */
	if (strcmp(cfg, DEFAULT_CFG_FILE) == 0) {
		int rc = snprintf(cfg_path, sizeof(cfg_path), "%s/%s", dirname(argv[0]), cfg);
		if (OTELC_IN_RANGE(rc, 0, (int)(sizeof(cfg_path) - 1))) {
			if (access(cfg_path, F_OK) == -1) {
				char *path = OTELC_STRDUP(__func__, __LINE__, cfg_path);

				if (_nNULL(path)) {
					rc = snprintf(cfg_path, sizeof(cfg_path), "%s/../%s", dirname(path), cfg);
					OTELC_SFREE(path);
				} else {
					rc = -1;
				}
			}

			if (OTELC_IN_RANGE(rc, 0, (int)(sizeof(cfg_path) - 1)))
				cfg = cfg_path;
		}
	}

	if (access(cfg, F_OK) == -1) {
		OTELC_LOG(stderr, "ERROR: Unable to find the configuration file '%s'", cfg);

		return EX_NOINPUT;
	}

	OTELC_LOG(stdout, "--- OpenTelemetry C Wrapper: %s ---", banner);
	OTELC_LOG(stdout, "Config: %s", cfg);
	OTELC_LOG(stdout, "Name:   %s", ctx_name);

#ifdef OTELC_DBG_MEM
	{
		static struct otelc_dbg_mem_data dbg_mem_data[1000000];
		static struct otelc_dbg_mem      dbg_mem;

		if (otelc_dbg_mem_init(&dbg_mem, dbg_mem_data, OTELC_TABLESIZE(dbg_mem_data)) == OTELC_RET_ERROR) {
			OTELC_LOG(stderr, "ERROR: Unable to initialize memory debugger");

			return EX_SOFTWARE;
		}
	}
#endif

	(void)otelc_runtime();
	otelc_ext_init(NULL, NULL, NULL);

	*cfg_file = cfg;

	return -1;
}


/***
 * NAME
 *   test_get_ctx_name - returns the configured context name
 *
 * SYNOPSIS
 *   const char *test_get_ctx_name(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Returns the context name selected on the command line via the -n /
 *   --name option, or DEFAULT_CTX_NAME when none was supplied.  The
 *   returned string is owned by the caller-supplied argv or by static
 *   storage and must not be freed.
 *
 * RETURN VALUE
 *   Returns a pointer to the active context name.
 */
const char *test_get_ctx_name(void)
{
	return ctx_name;
}


/***
 * NAME
 *   test_set_ctx - registers a library context for automatic cleanup
 *
 * SYNOPSIS
 *   void test_set_ctx(struct otelc_ctx **ctx)
 *
 * ARGUMENTS
 *   ctx - address of the context pointer variable
 *
 * DESCRIPTION
 *   Registers a context pointer so that test_done() can release it
 *   automatically during cleanup.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_set_ctx(struct otelc_ctx **ctx)
{
	registered_ctx = ctx;
}


/***
 * NAME
 *   test_set_tracer - registers a tracer for automatic cleanup
 *
 * SYNOPSIS
 *   void test_set_tracer(struct otelc_tracer **tracer)
 *
 * ARGUMENTS
 *   tracer - address of the tracer pointer variable
 *
 * DESCRIPTION
 *   Registers a tracer pointer so that test_done() can destroy it
 *   automatically during cleanup.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_set_tracer(struct otelc_tracer **tracer)
{
	registered_tracer = tracer;
}


/***
 * NAME
 *   test_set_meter - registers a meter for automatic cleanup
 *
 * SYNOPSIS
 *   void test_set_meter(struct otelc_meter **meter)
 *
 * ARGUMENTS
 *   meter - address of the meter pointer variable
 *
 * DESCRIPTION
 *   Registers a meter pointer so that test_done() can destroy it
 *   automatically during cleanup.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_set_meter(struct otelc_meter **meter)
{
	registered_meter = meter;
}


/***
 * NAME
 *   test_set_logger - registers a logger for automatic cleanup
 *
 * SYNOPSIS
 *   void test_set_logger(struct otelc_logger **logger)
 *
 * ARGUMENTS
 *   logger - address of the logger pointer variable
 *
 * DESCRIPTION
 *   Registers a logger pointer so that test_done() can destroy it
 *   automatically during cleanup.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
void test_set_logger(struct otelc_logger **logger)
{
	registered_logger = logger;
}


/***
 * NAME
 *   test_done - performs common test cleanup and prints the summary
 *
 * SYNOPSIS
 *   int test_done(int retval, char *otel_err)
 *
 * ARGUMENTS
 *   retval   - current exit status from the caller
 *   otel_err - error string allocated by the library, or NULL
 *
 * DESCRIPTION
 *   Destroys any registered tracer, meter, or logger, releases the
 *   registered context, deinitializes the OpenTelemetry library,
 *   frees the error string if it is non-NULL, and prints the test
 *   results summary.
 *
 * RETURN VALUE
 *   Returns EX_SOFTWARE if any tests failed, otherwise returns the
 *   value passed in via retval.
 */
int test_done(int retval, char *otel_err)
{
	otelc_deinit(registered_ctx, registered_tracer, registered_meter, registered_logger);

	OTELC_SFREE(otel_err);

	return test_summary(retval);
}


/***
 * NAME
 *   test_summary - prints the test results summary
 *
 * SYNOPSIS
 *   int test_summary(int retval)
 *
 * ARGUMENTS
 *   retval - current exit status from the caller
 *
 * DESCRIPTION
 *   Prints the final counts of passed, failed, skipped, and total tests.
 *   If any tests have failed, the return value is overridden to
 *   EX_SOFTWARE.
 *
 * RETURN VALUE
 *   Returns EX_SOFTWARE if any tests failed, otherwise returns the
 *   value passed in via retval.
 */
int test_summary(int retval)
{
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "--- Results: %d passed, %d failed, %d skipped, %d total ---", tests_passed, tests_failed, tests_skipped, tests_run);

	if (tests_failed > 0)
		retval = EX_SOFTWARE;

	return retval;
}


/***
 * NAME
 *   test_file_read - reads a whole file into an allocated buffer
 *
 * SYNOPSIS
 *   char *test_file_read(const char *path)
 *
 * ARGUMENTS
 *   path - name of the file to read
 *
 * DESCRIPTION
 *   Reads the complete contents of the named file into a newly allocated,
 *   NUL-terminated buffer.  The tests use this to inspect the files written
 *   by the per-instance ostream exporters after an instance has been
 *   destroyed, at which point the file is flushed and closed.  The caller
 *   owns the returned buffer and releases it with OTELC_FREE().
 *
 * RETURN VALUE
 *   Returns the allocated buffer with the file contents, or NULL if the file
 *   cannot be read or memory cannot be allocated.
 */
char *test_file_read(const char *path)
{
	char *retptr = NULL;
	FILE *file;
	long  size;

	file = fopen(path, "rb");
	if (_NULL(file))
		return NULL;

	if ((fseek(file, 0, SEEK_END) == 0) && ((size = ftell(file)) >= 0) && (fseek(file, 0, SEEK_SET) == 0)) {
		retptr = OTELC_MALLOC(__func__, __LINE__, (size_t)size + 1);
		if (_nNULL(retptr)) {
			if (fread(retptr, 1, (size_t)size, file) == (size_t)size) {
				retptr[size] = '\0';
			} else {
				OTELC_FREE(__func__, __LINE__, retptr);

				retptr = NULL;
			}
		}
	}

	(void)fclose(file);

	return retptr;
}


/***
 * NAME
 *   test_file_contains - checks whether a file contains a string
 *
 * SYNOPSIS
 *   int test_file_contains(const char *path, const char *needle)
 *
 * ARGUMENTS
 *   path   - name of the file to search
 *   needle - string to look for
 *
 * DESCRIPTION
 *   Reads the named file and searches its contents for the given string.
 *   A file that cannot be read is treated as not containing the string.
 *
 * RETURN VALUE
 *   Returns 1 if the file contains the string, 0 otherwise.
 */
int test_file_contains(const char *path, const char *needle)
{
	char *content;
	int   retval = 0;

	content = test_file_read(path);
	if (_nNULL(content)) {
		retval = _nNULL(strstr(content, needle));

		OTELC_FREE(__func__, __LINE__, content);
	}

	return retval;
}


/***
 * NAME
 *   test_file_count - counts occurrences of a string in a file
 *
 * SYNOPSIS
 *   int test_file_count(const char *path, const char *needle)
 *
 * ARGUMENTS
 *   path   - name of the file to search
 *   needle - string to count
 *
 * DESCRIPTION
 *   Reads the named file and counts how many times the given string occurs.
 *   A file that cannot be read and an empty needle both yield zero.
 *
 * RETURN VALUE
 *   Returns the number of occurrences found.
 */
int test_file_count(const char *path, const char *needle)
{
	char   *content, *pos;
	size_t  len;
	int     retval = 0;

	content = test_file_read(path);
	if (_nNULL(content)) {
		len = strlen(needle);
		if (len > 0) {
			pos = content;
			while ((pos = strstr(pos, needle)) != NULL) {
				retval++;
				pos += len;
			}
		}

		OTELC_FREE(__func__, __LINE__, content);
	}

	return retval;
}


/***
 * NAME
 *   test_metric_value - extracts an exported counter value from a file
 *
 * SYNOPSIS
 *   int64_t test_metric_value(const char *path, const char *instrument)
 *
 * ARGUMENTS
 *   path       - name of the file written by the ostream metric exporter
 *   instrument - name of the instrument whose value is extracted
 *
 * DESCRIPTION
 *   Scans the output of the ostream metric exporter for the block whose
 *   instrument name equals the given one and returns the number found on the
 *   next "value" line.  When the file holds several exports of the same
 *   instrument, the value of the last one wins, which for a cumulative counter
 *   is the final total.
 *
 * RETURN VALUE
 *   Returns the extracted value, or -1 if the file cannot be read or the
 *   instrument does not appear in it.
 */
int64_t test_metric_value(const char *path, const char *instrument)
{
	char       *content, *line, *next;
	const char *sep;
	int64_t     retval = -1;
	int         in_block = 0;

	content = test_file_read(path);
	if (_NULL(content))
		return retval;

	for (line = content; _nNULL(line); line = next) {
		next = strchr(line, '\n');
		if (_nNULL(next))
			*next++ = '\0';

		if (_nNULL(strstr(line, "instrument name"))) {
			/* Exact match: no name may hide in a longer one. */
			sep = strchr(line, ':');
			in_block = _nNULL(sep) && (strcmp(sep + 1 + strspn(sep + 1, " \t"), instrument) == 0);
		}
		else if ((in_block != 0) && _nNULL(strstr(line, "value"))) {
			sep = strchr(line, ':');
			if (_nNULL(sep))
				retval = (int64_t)strtoll(sep + 1, NULL, 10);

			in_block = 0;
		}
	}

	OTELC_FREE(__func__, __LINE__, content);

	return retval;
}


/*
 * Local variables:
 *  c-indent-level: 8
 *  c-basic-offset: 8
 * End:
 *
 * vi: noexpandtab shiftwidth=8 tabstop=8
 */
