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
#include "../include/include.h"
#include "test-util.h"


#define TEMP_YAML_FILE       "__test_yaml_tmp.yml"
#define TEMP_YAML_BAD_FILE   "__test_yaml_bad.yml"

static const char temp_yaml_content[] =
	"test:\n"
	"  scalar_value: hello\n"
	"  bool_value: true\n"
	"  int_value: 42\n"
	"  empty_value: \"\"\n"
	"  items:\n"
	"    - alpha\n"
	"    - beta\n"
	"    - gamma\n"
	"  mappings:\n"
	"    - name: one\n"
	"      value: first\n"
	"    - name: two\n"
	"      value: second\n"
	"  headers:\n"
	"    - key_c: \"\"\n"
	"    - key_d: val_d\n"
	"  node_ref: my_node\n"
	"  group: test_data\n"
	"\n"
	"groups:\n"
	"  test_data:\n"
	"    - key_a: val_a\n"
	"    - key_b: val_b\n"
	"\n"
	"nodes:\n"
	"  my_node:\n"
	"    type: example\n"
	"    enabled: true\n"
	"    count: 99\n"
	"    ratio: 3.14\n"
	"    bad_bool: maybe\n"
	"    big_count: 999999\n"
	"    big_ratio: 999.9\n"
	"    empty_num: \"\"\n"
	"    limits:\n"
	"      attribute_count: 128\n"
	"      big_count: 999999\n"
	"\n"
	"flat:\n"
	"  scope_name: legacy\n"
	"  enabled: true\n"
	"\n"
	"signals:\n"
	"  traces:\n"
	"    scope_name: legacy\n";


/***
 * NAME
 *   write_temp_yaml - writes the temporary YAML test file
 *
 * SYNOPSIS
 *   static int write_temp_yaml(const char *path)
 *
 * ARGUMENTS
 *   path - path to the temporary YAML file
 *
 * DESCRIPTION
 *   Creates a small YAML file with known content for controlled testing of the
 *   YAML parsing functions.
 *
 * RETURN VALUE
 *   Returns 0 on success, or -1 on failure.
 */
static int write_temp_yaml(const char *path)
{
	FILE *fp;

	fp = fopen(path, "w");
	if (_NULL(fp))
		return -1;

	(void)fwrite(temp_yaml_content, 1, sizeof(temp_yaml_content) - 1, fp);
	(void)fclose(fp);

	return 0;
}


/***
 * NAME
 *   write_yaml_content - writes arbitrary YAML content to a file
 *
 * SYNOPSIS
 *   static int write_yaml_content(const char *path, const char *content)
 *
 * ARGUMENTS
 *   path    - path to the YAML file to write
 *   content - null-terminated content to store in the file
 *
 * DESCRIPTION
 *   Creates a YAML file with the supplied content for controlled testing of
 *   the load-failure paths of the YAML parsing functions.
 *
 * RETURN VALUE
 *   Returns 0 on success, or -1 on failure.
 */
static int write_yaml_content(const char *path, const char *content)
{
	FILE *fp;

	fp = fopen(path, "w");
	if (_NULL(fp))
		return -1;

	(void)fwrite(content, 1, strlen(content), fp);
	(void)fclose(fp);

	return 0;
}


/***
 * NAME
 *   test_yaml_open_valid - tests opening a valid YAML file
 *
 * SYNOPSIS
 *   static void test_yaml_open_valid(const char *yaml_file)
 *
 * ARGUMENTS
 *   yaml_file - path to a valid YAML file
 *
 * DESCRIPTION
 *   Verifies that yaml_open() returns a non-nullptr document pointer when given
 *   a valid YAML file.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_open_valid(const char *yaml_file)
{
	OTEL_YAML_DOC *doc;
	char          *err = nullptr;
	int            result = TEST_FAIL;

	doc = yaml_open(yaml_file, &err);
	if (_nNULL(doc))
		result = TEST_PASS;

	yaml_close(&doc);

	OTELC_SFREE(err);

	test_report("yaml_open valid file", result);
}


/***
 * NAME
 *   test_yaml_open_null - tests opening with nullptr file path
 *
 * SYNOPSIS
 *   static void test_yaml_open_null(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that yaml_open() returns nullptr and sets an error message when
 *   given a nullptr file path.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_open_null(void)
{
	OTEL_YAML_DOC *doc;
	char          *err = nullptr;
	int            result = TEST_FAIL;

	doc = yaml_open(nullptr, &err);
	if (_NULL(doc))
		result = TEST_PASS;

	yaml_close(&doc);

	OTELC_SFREE(err);

	test_report("yaml_open nullptr file", result);
}


/***
 * NAME
 *   test_yaml_open_nonexistent - tests opening a non-existent file
 *
 * SYNOPSIS
 *   static void test_yaml_open_nonexistent(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that yaml_open() returns nullptr when given a path to a file that
 *   does not exist.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_open_nonexistent(void)
{
	OTEL_YAML_DOC *doc;
	char          *err = nullptr;
	int            result = TEST_FAIL;

	doc = yaml_open("/nonexistent/path/to/file.yml", &err);
	if (_NULL(doc))
		result = TEST_PASS;

	yaml_close(&doc);

	OTELC_SFREE(err);

	test_report("yaml_open nonexistent file", result);
}


/***
 * NAME
 *   test_yaml_open_malformed - tests opening a malformed YAML file
 *
 * SYNOPSIS
 *   static void test_yaml_open_malformed(const char *path)
 *
 * ARGUMENTS
 *   path - path of the temporary file used for the malformed document
 *
 * DESCRIPTION
 *   Verifies that yaml_open() returns nullptr and sets an error message when
 *   the document cannot be parsed, instead of aborting through the backend
 *   error handler.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_open_malformed(const char *path)
{
	OTEL_YAML_DOC *doc;
	char          *err = nullptr;
	int            result = TEST_FAIL;

	if (write_yaml_content(path, "signals:\n  traces: [unclosed\n bad ::: value\n") == -1) {
		test_report("yaml_open malformed file", result);

		return;
	}

	doc = yaml_open(path, &err);
	if (_NULL(doc) && _nNULL(err))
		result = TEST_PASS;

	yaml_close(&doc);

	OTELC_SFREE(err);
	(void)unlink(path);

	test_report("yaml_open malformed file", result);
}


#ifndef HAVE_LIBFYAML_H

/***
 * NAME
 *   test_yaml_open_duplicate_key - tests rejection of duplicate mapping keys
 *
 * SYNOPSIS
 *   static void test_yaml_open_duplicate_key(const char *path)
 *
 * ARGUMENTS
 *   path - path of the temporary file used for the duplicate-key document
 *
 * DESCRIPTION
 *   Verifies that yaml_open() rejects a document whose mapping repeats a key
 *   and reports the offending node path.  The duplicate-key scan exists only
 *   in the rapidyaml build, so the test is compiled out with libfyaml.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_open_duplicate_key(const char *path)
{
	OTEL_YAML_DOC *doc;
	char          *err = nullptr;
	int            result = TEST_FAIL;

	if (write_yaml_content(path, "test:\n  key: one\n  key: two\n") == -1) {
		test_report("yaml_open duplicate key", result);

		return;
	}

	doc = yaml_open(path, &err);
	if (_NULL(doc) && _nNULL(err) && _nNULL(strstr(err, "Duplicate")))
		result = TEST_PASS;

	yaml_close(&doc);

	OTELC_SFREE(err);
	(void)unlink(path);

	test_report("yaml_open duplicate key", result);
}

#endif /* !HAVE_LIBFYAML_H */


/***
 * NAME
 *   test_yaml_close_valid - tests closing a valid YAML document
 *
 * SYNOPSIS
 *   static void test_yaml_close_valid(const char *yaml_file)
 *
 * ARGUMENTS
 *   yaml_file - path to a valid YAML file
 *
 * DESCRIPTION
 *   Verifies that yaml_close() sets the document pointer to nullptr after
 *   closing it.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_close_valid(const char *yaml_file)
{
	OTEL_YAML_DOC *doc;
	char          *err = nullptr;
	int            result = TEST_FAIL;

	doc = yaml_open(yaml_file, &err);
	if (_nNULL(doc)) {
		yaml_close(&doc);

		if (_NULL(doc))
			result = TEST_PASS;
	}

	OTELC_SFREE(err);

	test_report("yaml_close sets pointer to nullptr", result);
}


/***
 * NAME
 *   test_yaml_close_null - tests closing a nullptr document
 *
 * SYNOPSIS
 *   static void test_yaml_close_null(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that yaml_close() does not crash when given a nullptr pointer.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_close_null(void)
{
	OTEL_YAML_DOC *doc = nullptr;

	yaml_close(&doc);
	yaml_close(nullptr);

	test_report("yaml_close nullptr (no crash)", TEST_PASS);
}


/***
 * NAME
 *   test_yaml_read_valid - tests reading a valid YAML file
 *
 * SYNOPSIS
 *   static void test_yaml_read_valid(const char *yaml_file)
 *
 * ARGUMENTS
 *   yaml_file - path to a valid YAML file
 *
 * DESCRIPTION
 *   Verifies that yaml_read() returns a non-nullptr string containing YAML
 *   content.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_read_valid(const char *yaml_file)
{
	char *content, *err = nullptr;
	int   result = TEST_FAIL;

	content = yaml_read(yaml_file, &err);
	if (_nNULL(content)) {
		if (strlen(content) > 0)
			result = TEST_PASS;

		OTELC_SFREE(content);
	}

	OTELC_SFREE(err);

	test_report("yaml_read valid file", result);
}


/***
 * NAME
 *   test_yaml_read_null - tests reading with nullptr file path
 *
 * SYNOPSIS
 *   static void test_yaml_read_null(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that yaml_read() returns nullptr when given a nullptr file path.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_read_null(void)
{
	char *content, *err = nullptr;
	int   result = TEST_FAIL;

	content = yaml_read(nullptr, &err);
	if (_NULL(content))
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_read nullptr file", result);
}


/***
 * NAME
 *   test_yaml_read_nonexistent - tests reading a non-existent file
 *
 * SYNOPSIS
 *   static void test_yaml_read_nonexistent(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that yaml_read() returns nullptr when given a path to a file that
 *   does not exist.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_read_nonexistent(void)
{
	char *content, *err = nullptr;
	int   result = TEST_FAIL;

	content = yaml_read("/nonexistent/path/to/file.yml", &err);
	if (_NULL(content))
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_read nonexistent file", result);
}


/***
 * NAME
 *   test_yaml_find_existing - tests finding an existing scalar value
 *
 * SYNOPSIS
 *   static void test_yaml_find_existing(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_find() returns 1 and populates the data pointer when
 *   given a valid path to an existing scalar node.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_existing(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_find(doc, &err, true, "scalar_value", "/test/scalar_value", data, sizeof(data)) == 1)
		if (_nNULL(data) && (strcmp(data, "hello") == 0))
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_find existing scalar", result);
}


/***
 * NAME
 *   test_yaml_find_nonexistent_mandatory - tests finding a non-existent mandatory path
 *
 * SYNOPSIS
 *   static void test_yaml_find_nonexistent_mandatory(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_find() returns an error when a mandatory path does not
 *   exist in the document.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_nonexistent_mandatory(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_find(doc, &err, true, "missing", "/nonexistent/path", data, sizeof(data)) == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_find nonexistent mandatory", result);
}


/***
 * NAME
 *   test_yaml_find_nonexistent_optional - tests finding a non-existent optional path
 *
 * SYNOPSIS
 *   static void test_yaml_find_nonexistent_optional(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_find() returns 0 when a non-mandatory path does not
 *   exist in the document.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_nonexistent_optional(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_find(doc, &err, false, "missing", "/nonexistent/path", data, sizeof(data)) == 0)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_find nonexistent optional", result);
}


/***
 * NAME
 *   test_yaml_find_empty_value - tests handling of an empty scalar value
 *
 * SYNOPSIS
 *   static void test_yaml_find_empty_value(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_find() treats a node with an empty value as not found
 *   and leaves the data buffer untouched.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_empty_value(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ] = "", *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_find(doc, &err, false, "empty_value", "/test/empty_value", data, sizeof(data)) == 0)
		if (*data == '\0')
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_find empty value", result);
}


/***
 * NAME
 *   test_yaml_find_null_doc - tests yaml_find with nullptr document
 *
 * SYNOPSIS
 *   static void test_yaml_find_null_doc(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that yaml_find() returns an error when given a nullptr document
 *   pointer.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_null_doc(void)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_find(nullptr, &err, true, "test", "/test/value", data, sizeof(data)) == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_find nullptr document", result);
}


/***
 * NAME
 *   test_yaml_find_null_path - tests yaml_find with nullptr path
 *
 * SYNOPSIS
 *   static void test_yaml_find_null_path(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_find() returns an error when given a nullptr path.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_null_path(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_find(doc, &err, true, "test", nullptr, data, sizeof(data)) == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_find nullptr path", result);
}


/***
 * NAME
 *   test_yaml_is_sequence_true - tests yaml_is_sequence with a sequence node
 *
 * SYNOPSIS
 *   static void test_yaml_is_sequence_true(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_is_sequence() returns true for a node that is a YAML
 *   sequence.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_is_sequence_true(OTEL_YAML_DOC *doc)
{
	int result = TEST_FAIL;

	if (yaml_is_sequence(doc, "/test/items"))
		result = TEST_PASS;

	test_report("yaml_is_sequence on sequence node", result);
}


/***
 * NAME
 *   test_yaml_is_sequence_false - tests yaml_is_sequence with a scalar node
 *
 * SYNOPSIS
 *   static void test_yaml_is_sequence_false(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_is_sequence() returns false for a scalar node.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_is_sequence_false(OTEL_YAML_DOC *doc)
{
	int result = TEST_FAIL;

	if (!yaml_is_sequence(doc, "/test/scalar_value"))
		result = TEST_PASS;

	test_report("yaml_is_sequence on scalar node", result);
}


/***
 * NAME
 *   test_yaml_is_sequence_nonexistent - tests yaml_is_sequence with non-existent path
 *
 * SYNOPSIS
 *   static void test_yaml_is_sequence_nonexistent(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_is_sequence() returns false for a non-existent path.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_is_sequence_nonexistent(OTEL_YAML_DOC *doc)
{
	int result = TEST_FAIL;

	if (!yaml_is_sequence(doc, "/nonexistent/path"))
		result = TEST_PASS;

	test_report("yaml_is_sequence nonexistent path", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_len_valid - tests getting the length of a valid sequence
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_len_valid(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence_len() returns the correct number of items
 *   in a sequence.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_len_valid(OTEL_YAML_DOC *doc)
{
	char *err = nullptr;
	int   result = TEST_FAIL;

	if (yaml_get_sequence_len(doc, &err, "/test/items") == 3)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_sequence_len valid sequence", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_len_nonseq - tests getting sequence length of a non-sequence
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_len_nonseq(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence_len() returns an error for a path that is
 *   not a sequence.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_len_nonseq(OTEL_YAML_DOC *doc)
{
	char *err = nullptr;
	int   result = TEST_FAIL;

	if (yaml_get_sequence_len(doc, &err, "/test/scalar_value") == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_sequence_len non-sequence", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_value_valid - tests getting a value from a scalar sequence
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_value_valid(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence_value() returns the correct scalar value
 *   at a given index in a sequence.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_value_valid(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_get_sequence_value(doc, &err, "/test/items", 0, data, sizeof(data)) == 1)
		if (_nNULL(data) && (strcmp(data, "alpha") == 0))
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_sequence_value valid index", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_value_oob - tests getting a value at an out-of-bounds index
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_value_oob(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence_value() returns an error when the index
 *   is out of bounds.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_value_oob(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_get_sequence_value(doc, &err, "/test/items", 99, data, sizeof(data)) == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_sequence_value out-of-bounds", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_valid - tests extracting a sequence of mappings
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_valid(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence() populates a text map with the correct
 *   key-value pairs from a sequence of mappings.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_valid(OTEL_YAML_DOC *doc)
{
	struct otelc_text_map *map = nullptr;
	char                  *err = nullptr;
	int                    result = TEST_FAIL;

	if (yaml_get_sequence(doc, &err, "/test/mappings", &map) == 2)
		if (_nNULL(map) && (map->count > 0))
			result = TEST_PASS;

	if (_nNULL(map))
		otelc_text_map_destroy(&map);

	OTELC_SFREE(err);

	test_report("yaml_get_sequence mappings", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_empty_value - tests sequence entries with empty values
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_empty_value(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence() stores an entry with an empty value as
 *   an empty string instead of reading past the scalar.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_empty_value(OTEL_YAML_DOC *doc)
{
	struct otelc_text_map *map = nullptr;
	char                  *err = nullptr;
	int                    result = TEST_FAIL;

	if (yaml_get_sequence(doc, &err, "/test/headers", &map) == 2)
		if (_nNULL(map) && (map->count == 2) && (strcmp(map->key[0], "key_c") == 0) && (*(map->value[0]) == '\0'))
			result = TEST_PASS;

	if (_nNULL(map))
		otelc_text_map_destroy(&map);

	OTELC_SFREE(err);

	test_report("yaml_get_sequence empty value", result);
}


/***
 * NAME
 *   test_yaml_find_sequence_valid - tests finding a named sequence
 *
 * SYNOPSIS
 *   static void test_yaml_find_sequence_valid(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_find_sequence() locates a named sequence and populates
 *   a text map with its key-value pairs.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_find_sequence_valid(OTEL_YAML_DOC *doc)
{
	struct otelc_text_map *map = nullptr;
	char                  *err = nullptr;
	int                    result = TEST_FAIL;

	if (yaml_find_sequence(doc, &err, true, "/test/group", "groups", &map) == 2)
		if (_nNULL(map) && (map->count > 0))
			result = TEST_PASS;

	if (_nNULL(map))
		otelc_text_map_destroy(&map);

	OTELC_SFREE(err);

	test_report("yaml_find_sequence valid", result);
}


/***
 * NAME
 *   test_yaml_get_node_from_name_str - tests retrieving a string property by node name
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_from_name_str(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() correctly retrieves a string property
 *   from a named node when called with a direct name.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_from_name_str(OTEL_YAML_DOC *doc)
{
	char type_buf[64] = "", *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_STR, 1, "/nodes/%s/type", type_buf, OTEL_CAST_STATIC(int, sizeof(type_buf)),
		OTEL_YAML_END);

	if (rc >= 1)
		if (strcmp(type_buf, "example") == 0)
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node STR via name", result);
}


/***
 * NAME
 *   test_yaml_get_node_from_name_bool - tests retrieving a boolean property by node name
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_from_name_bool(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() correctly retrieves a boolean property
 *   from a named node when called with a direct name.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_from_name_bool(OTEL_YAML_DOC *doc)
{
	char *err = nullptr;
	int   enabled = 0, rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_BOOL, 1, "/nodes/%s/enabled", &enabled,
		OTEL_YAML_END);

	if (rc >= 1)
		if (enabled == 1)
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node BOOL via name", result);
}


/***
 * NAME
 *   test_yaml_get_node_from_name_int64 - tests retrieving an integer property by node name
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_from_name_int64(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() correctly retrieves an int64 property
 *   from a named node when called with a direct name.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_from_name_int64(OTEL_YAML_DOC *doc)
{
	char    *err = nullptr;
	int64_t  count = 0;
	int      rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_INT64, 1, "/nodes/%s/count", &count, INT64_C(0), INT64_C(1000),
		OTEL_YAML_END);

	if (rc >= 1)
		if (count == 99)
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node INT64 via name", result);
}


/***
 * NAME
 *   test_yaml_get_node_from_name_double - tests retrieving a double property by node name
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_from_name_double(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() correctly retrieves a double property
 *   from a named node and validates it within the given range.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_from_name_double(OTEL_YAML_DOC *doc)
{
	char  *err = nullptr;
	double ratio = 0.0;
	int    rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_DOUBLE, 1, "/nodes/%s/ratio", &ratio, 0.0, 100.0,
		OTEL_YAML_END);

	if (rc >= 1)
		if ((ratio > 3.13) && (ratio < 3.15))
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node DOUBLE via name", result);
}


/***
 * NAME
 *   test_yaml_get_node_from_name_multi - tests retrieving multiple properties in one call
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_from_name_multi(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() correctly retrieves multiple properties
 *   of different types in a single variadic call when using a direct name.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_from_name_multi(OTEL_YAML_DOC *doc)
{
	char    type_buf[64] = "", *err = nullptr;
	int64_t count = 0;
	double  ratio = 0.0;
	int     enabled = 0, rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_STR,    1, "/nodes/%s/type",    type_buf, OTEL_CAST_STATIC(int, sizeof(type_buf)),
		OTEL_YAML_BOOL,   1, "/nodes/%s/enabled", &enabled,
		OTEL_YAML_INT64,  1, "/nodes/%s/count",   &count, INT64_C(0), INT64_C(1000),
		OTEL_YAML_DOUBLE, 1, "/nodes/%s/ratio",   &ratio, 0.0, 100.0,
		OTEL_YAML_END);

	if (rc >= 4)
		if ((strcmp(type_buf, "example") == 0) && (enabled == 1) && (count == 99) && (ratio > 3.13) && (ratio < 3.15))
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node multi via name", result);
}


/***
 * NAME
 *   test_yaml_get_node_str - tests retrieving a node property via path indirection
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_str(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() resolves the node name from a YAML path
 *   and then retrieves a property using the resolved name.  The path
 *   /test/node_ref contains "my_node", which is then used to look up
 *   /nodes/%s/type.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_str(OTEL_YAML_DOC *doc)
{
	char type_buf[64] = "", *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, true, "node", "/test/node_ref", nullptr,
		OTEL_YAML_STR, 1, "/nodes/%s/type", type_buf, OTEL_CAST_STATIC(int, sizeof(type_buf)),
		OTEL_YAML_END);

	if (rc >= 1)
		if (strcmp(type_buf, "example") == 0)
			result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node STR via path indirection", result);
}


/***
 * NAME
 *   test_yaml_get_node_mandatory_missing - tests missing mandatory property
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_mandatory_missing(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() returns an error when a mandatory property
 *   does not exist in the document.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_mandatory_missing(OTEL_YAML_DOC *doc)
{
	char type_buf[64] = "", *err = nullptr;
	int  rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_STR, 1, "/nodes/%s/nonexistent", type_buf, OTEL_CAST_STATIC(int, sizeof(type_buf)),
		OTEL_YAML_END);

	if (rc == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node mandatory missing", result);
}


/***
 * NAME
 *   test_yaml_get_node_optional_missing - tests missing optional property
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_optional_missing(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() skips a missing optional property without
 *   error and still returns the count of successfully parsed properties.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_optional_missing(OTEL_YAML_DOC *doc)
{
	char type_buf[64] = "", *err = nullptr;
	int  rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_STR, 0, "/nodes/%s/nonexistent", type_buf, OTEL_CAST_STATIC(int, sizeof(type_buf)),
		OTEL_YAML_STR, 1, "/nodes/%s/type", type_buf, OTEL_CAST_STATIC(int, sizeof(type_buf)),
		OTEL_YAML_END);

	if ((rc == 1) && (strcmp(type_buf, "example") == 0))
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node optional missing", result);
}


/***
 * NAME
 *   test_yaml_get_node_empty_num - tests handling of an empty numeric value
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_empty_num(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() treats an empty numeric value as absent and
 *   does not overwrite the caller's default, even when zero is in range.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_empty_num(OTEL_YAML_DOC *doc)
{
	char    *err = nullptr;
	int64_t  num = 42;
	int      rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_INT64, 0, "/nodes/%s/empty_num", &num, INT64_C(0), INT64_C(100),
		OTEL_YAML_END);

	if ((rc == 0) && (num == 42))
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node empty number", result);
}


/***
 * NAME
 *   test_yaml_get_node_invalid_bool - tests rejection of an invalid boolean value
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_invalid_bool(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() returns an error when a BOOL property
 *   contains a value other than "true", "false", "1", or "0".
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_invalid_bool(OTEL_YAML_DOC *doc)
{
	char *err = nullptr;
	int   bad_bool = 0, rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_BOOL, 1, "/nodes/%s/bad_bool", &bad_bool,
		OTEL_YAML_END);

	if (rc == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node invalid bool", result);
}


/***
 * NAME
 *   test_yaml_get_node_int64_out_of_range - tests rejection of out-of-range int64
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_int64_out_of_range(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() returns an error when an INT64 property
 *   value falls outside the specified range.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_int64_out_of_range(OTEL_YAML_DOC *doc)
{
	char    *err = nullptr;
	int64_t  count = 0;
	int      rc, result = TEST_FAIL;

	/* big_count is 999999; range [0, 100] rejects it. */
	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_INT64, 1, "/nodes/%s/big_count", &count, INT64_C(0), INT64_C(100),
		OTEL_YAML_END);

	if (rc == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node int64 out of range", result);
}


/***
 * NAME
 *   test_yaml_get_node_int64_sub - tests a nested integer property
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_int64_sub(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() retrieves an integer property nested one
 *   level below the named node, the layout the provider limits use.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_int64_sub(OTEL_YAML_DOC *doc)
{
	char    *err = nullptr;
	int64_t  count = 0;
	int      rc, result = TEST_FAIL;

	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_INT64, 0, "/nodes/%s/limits/attribute_count", &count, INT64_C(0), OTELC_INT64_C_EXPAND(OTEL_YAML_ARG_UINT32_MAX),
		OTEL_YAML_END);

	if ((rc == 1) && (count == 128))
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node nested int64", result);
}


/***
 * NAME
 *   test_yaml_get_node_int64_sub_out_of_range - rejects an out-of-range nested integer
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_int64_sub_out_of_range(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() rejects a nested integer property whose
 *   value falls outside the specified range.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_int64_sub_out_of_range(OTEL_YAML_DOC *doc)
{
	char    *err = nullptr;
	int64_t  count = 0;
	int      rc, result = TEST_FAIL;

	/* big_count is 999999; range [0, 100] rejects it. */
	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_INT64, 1, "/nodes/%s/limits/big_count", &count, INT64_C(0), INT64_C(100),
		OTEL_YAML_END);

	if (rc == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node nested int64 out of range", result);
}


/***
 * NAME
 *   test_yaml_get_node_double_out_of_range - tests rejection of out-of-range double
 *
 * SYNOPSIS
 *   static void test_yaml_get_node_double_out_of_range(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_node() returns an error when a DOUBLE property
 *   value falls outside the specified range.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_node_double_out_of_range(OTEL_YAML_DOC *doc)
{
	char  *err = nullptr;
	double ratio = 0.0;
	int    rc, result = TEST_FAIL;

	/* big_ratio is 999.9; range [0.0, 10.0] rejects it. */
	rc = yaml_get_node(doc, &err, false, "node", nullptr, "my_node",
		OTEL_YAML_DOUBLE, 1, "/nodes/%s/big_ratio", &ratio, 0.0, 10.0,
		OTEL_YAML_END);

	if (rc == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_node double out of range", result);
}


/***
 * NAME
 *   test_yaml_get_sequence_value_negative - tests getting a value at a negative index
 *
 * SYNOPSIS
 *   static void test_yaml_get_sequence_value_negative(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - pointer to the parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_get_sequence_value() returns an error when the index
 *   is negative.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_get_sequence_value_negative(OTEL_YAML_DOC *doc)
{
	char data[OTEL_YAML_BUFSIZ], *err = nullptr;
	int  result = TEST_FAIL;

	if (yaml_get_sequence_value(doc, &err, "/test/items", -1, data, sizeof(data)) == OTELC_RET_ERROR)
		result = TEST_PASS;

	OTELC_SFREE(err);

	test_report("yaml_get_sequence_value negative index", result);
}


/***
 * NAME
 *   test_yaml_resolve_prefix_named - resolves a present named entry
 *
 * SYNOPSIS
 *   static void test_yaml_resolve_prefix_named(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_resolve_prefix() returns the "<base>/<name>" path when
 *   that node is present in the document.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_resolve_prefix_named(OTEL_YAML_DOC *doc)
{
	char *prefix = nullptr, *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_resolve_prefix(doc, &err, "/nodes", "my_node", "default", &prefix);
	if ((rc == OTELC_RET_OK) && (strcmp(prefix, "/nodes/my_node") == 0))
		result = TEST_PASS;

	OTELC_SFREE(prefix);
	OTELC_SFREE(err);

	test_report("yaml_resolve_prefix named entry", result);
}


/***
 * NAME
 *   test_yaml_resolve_prefix_fallback - falls back when the named entry is missing
 *
 * SYNOPSIS
 *   static void test_yaml_resolve_prefix_fallback(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_resolve_prefix() returns the "<base>/<fallback>" path
 *   when the requested name is absent but the fallback node exists.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_resolve_prefix_fallback(OTEL_YAML_DOC *doc)
{
	char *prefix = nullptr, *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_resolve_prefix(doc, &err, "/nodes", "missing", "my_node", &prefix);
	if ((rc == OTELC_RET_OK) && (strcmp(prefix, "/nodes/my_node") == 0))
		result = TEST_PASS;

	OTELC_SFREE(prefix);
	OTELC_SFREE(err);

	test_report("yaml_resolve_prefix fallback", result);
}


/***
 * NAME
 *   test_yaml_resolve_prefix_flat - falls back to the legacy flat layout
 *
 * SYNOPSIS
 *   static void test_yaml_resolve_prefix_flat(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_resolve_prefix() returns the base path itself when the
 *   named and the fallback nodes are both absent but the base node keeps the
 *   settings directly, which is recognized through the scope_name key.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_resolve_prefix_flat(OTEL_YAML_DOC *doc)
{
	char *prefix = nullptr, *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_resolve_prefix(doc, &err, "/flat", "missing", "also_missing", &prefix);
	if ((rc == OTELC_RET_OK) && (strcmp(prefix, "/flat") == 0))
		result = TEST_PASS;

	OTELC_SFREE(prefix);
	OTELC_SFREE(err);

	test_report("yaml_resolve_prefix flat layout", result);
}


/***
 * NAME
 *   test_yaml_resolve_prefix_none - reports an error when neither candidate exists
 *
 * SYNOPSIS
 *   static void test_yaml_resolve_prefix_none(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_resolve_prefix() returns OTELC_RET_ERROR and sets an
 *   error message when neither the named nor the fallback node is present and
 *   the base node does not carry the scope_name marker of the flat layout.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_resolve_prefix_none(OTEL_YAML_DOC *doc)
{
	char *prefix = nullptr, *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_resolve_prefix(doc, &err, "/nodes", "missing", "also_missing", &prefix);
	if ((rc == OTELC_RET_ERROR) && _nNULL(err))
		result = TEST_PASS;

	OTELC_SFREE(prefix);
	OTELC_SFREE(err);

	test_report("yaml_resolve_prefix none found", result);
}


/***
 * NAME
 *   test_yaml_resolve_prefix_null_name - skips a null name and uses the fallback
 *
 * SYNOPSIS
 *   static void test_yaml_resolve_prefix_null_name(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_resolve_prefix() treats a nullptr name as absent and
 *   uses the fallback when the fallback node exists.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_resolve_prefix_null_name(OTEL_YAML_DOC *doc)
{
	char *prefix = nullptr, *err = nullptr;
	int   rc, result = TEST_FAIL;

	rc = yaml_resolve_prefix(doc, &err, "/nodes", nullptr, "my_node", &prefix);
	if ((rc == OTELC_RET_OK) && (strcmp(prefix, "/nodes/my_node") == 0))
		result = TEST_PASS;

	OTELC_SFREE(prefix);
	OTELC_SFREE(err);

	test_report("yaml_resolve_prefix null name", result);
}


/***
 * NAME
 *   test_yaml_resolve_prefix_invalid_args - rejects invalid argument values
 *
 * SYNOPSIS
 *   static void test_yaml_resolve_prefix_invalid_args(OTEL_YAML_DOC *doc)
 *
 * ARGUMENTS
 *   doc - parsed YAML document
 *
 * DESCRIPTION
 *   Verifies that yaml_resolve_prefix() returns OTELC_RET_ERROR when the
 *   document, base path, or output buffer arguments are invalid.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_yaml_resolve_prefix_invalid_args(OTEL_YAML_DOC *doc)
{
	char *prefix = nullptr, *err = nullptr;
	int   result = TEST_PASS;

	if (yaml_resolve_prefix(nullptr, &err, "/nodes", "my_node", "default", &prefix) != OTELC_RET_ERROR)
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(prefix);
	OTELC_SFREE_CLEAR(err);

	if (yaml_resolve_prefix(doc, &err, nullptr, "my_node", "default", &prefix) != OTELC_RET_ERROR)
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(prefix);
	OTELC_SFREE_CLEAR(err);

	if (yaml_resolve_prefix(doc, &err, "/nodes", "my_node", "default", nullptr) != OTELC_RET_ERROR)
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(err);

	test_report("yaml_resolve_prefix invalid args", result);
}


/***
 * NAME
 *   test_otelc_init_valid - tests library initialization with a valid file
 *
 * SYNOPSIS
 *   static void test_otelc_init_valid(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Verifies that otelc_init() returns a non-null context when given a valid
 *   configuration file and a context name, and releases the resulting context.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_init_valid(const char *cfg_file)
{
	struct otelc_ctx *ctx;
	char             *err = nullptr;
	int               result = TEST_FAIL;

	ctx = otelc_init(cfg_file, DEFAULT_CTX_NAME, &err);
	if (_nNULL(ctx))
		result = TEST_PASS;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE(err);

	test_report("otelc_init valid file", result);
}


/***
 * NAME
 *   test_otelc_init_null_file - tests library initialization with a null file path
 *
 * SYNOPSIS
 *   static void test_otelc_init_null_file(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Verifies that otelc_init() returns nullptr when given a nullptr
 *   configuration file path.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_init_null_file(void)
{
	struct otelc_ctx *ctx;
	char             *err = nullptr;
	int               result = TEST_FAIL;

	ctx = otelc_init(nullptr, DEFAULT_CTX_NAME, &err);
	if (_NULL(ctx))
		result = TEST_PASS;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE(err);

	test_report("otelc_init nullptr file", result);
}


/***
 * NAME
 *   test_otelc_init_null_name - tests library initialization with a null name
 *
 * SYNOPSIS
 *   static void test_otelc_init_null_name(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Verifies that otelc_init() accepts a nullptr context name as well as an
 *   empty one and substitutes the default context name for both, so the two
 *   spellings of an unset name produce the same context.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_init_null_name(const char *cfg_file)
{
	struct otelc_ctx *ctx;
	char             *err = nullptr;
	int               result = TEST_PASS;

	ctx = otelc_init(cfg_file, nullptr, &err);
	if (_NULL(ctx) || (strcmp(ctx->name, DEFAULT_CTX_NAME) != 0))
		result = TEST_FAIL;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	ctx = otelc_init(cfg_file, "", &err);
	if (_NULL(ctx) || (strcmp(ctx->name, DEFAULT_CTX_NAME) != 0))
		result = TEST_FAIL;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE(err);

	test_report("otelc_init nullptr/empty name", result);
}


/***
 * NAME
 *   test_otelc_init_percent_name - tests rejection of a '%' in the context name
 *
 * SYNOPSIS
 *   static void test_otelc_init_percent_name(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Verifies that otelc_init() and otelc_cfg_validate() both reject a context
 *   name containing the '%' character with the same error message, so that a
 *   name no signal instance could ever be created against never yields a
 *   context and never passes the configuration check.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_init_percent_name(const char *cfg_file)
{
	struct otelc_ctx *ctx;
	char             *err = nullptr, expect[128];
	int               result = TEST_PASS;

	(void)snprintf(expect, sizeof(expect), OTEL_ERROR_MSG_CTX_NAME, "web%1");

	ctx = otelc_init(cfg_file, "web%1", &err);
	if (_nNULL(ctx) || _NULL(err) || (strcmp(err, expect) != 0))
		result = TEST_FAIL;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	if ((otelc_cfg_validate(cfg_file, "web%1", &err) != OTELC_RET_ERROR) || _NULL(err) || (strcmp(err, expect) != 0))
		result = TEST_FAIL;

	OTELC_SFREE(err);

	test_report("otelc_init percent in name", result);
}


/***
 * NAME
 *   nstates_are - compares the recorded name states of a context
 *
 * SYNOPSIS
 *   static bool nstates_are(const struct otelc_ctx *ctx, otelc_ctx_name_t traces, otelc_ctx_name_t metrics, otelc_ctx_name_t logs)
 *
 * ARGUMENTS
 *   ctx     - library context to examine
 *   traces  - expected state of the traces signal section
 *   metrics - expected state of the metrics signal section
 *   logs    - expected state of the logs signal section
 *
 * DESCRIPTION
 *   Compares the per-signal name resolution states reported by the exported
 *   otelc_ctx_nstate_get() accessor for the given context against the expected
 *   values.
 *
 * RETURN VALUE
 *   Returns true when the context exists and all states match, false otherwise.
 */
static bool nstates_are(const struct otelc_ctx *ctx, otelc_ctx_name_t traces, otelc_ctx_name_t metrics, otelc_ctx_name_t logs)
{
	if (_NULL(ctx))
		return false;

	return (otelc_ctx_nstate_get(ctx, OTELC_SIGNAL_TRACES, nullptr, 0) == traces) && (otelc_ctx_nstate_get(ctx, OTELC_SIGNAL_METRICS, nullptr, 0) == metrics) && (otelc_ctx_nstate_get(ctx, OTELC_SIGNAL_LOGS, nullptr, 0) == logs);
}


/***
 * NAME
 *   test_otelc_init_nstate - tests the recorded per-signal name states
 *
 * SYNOPSIS
 *   static void test_otelc_init_nstate(const char *cfg_file, const char *temp_file)
 *
 * ARGUMENTS
 *   cfg_file  - path to the YAML configuration file with named entries
 *   temp_file - path to the temporary YAML file with a flat traces section
 *
 * DESCRIPTION
 *   Verifies that otelc_init() records the expected name resolution state for
 *   each signal section: the 'default' entries serve an unset name, a named
 *   entry is reported as found, a missing name falls back to 'default', and
 *   the temporary file's flat traces section is reported as the flat layout
 *   while its absent sections are reported as absent.  The states are read
 *   through otelc_ctx_nstate_get(), whose rejection of a null context and an
 *   out-of-range signal is checked as well, together with the messages the
 *   accessor copies into the caller's buffer for a state and for both rejected
 *   arguments.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_init_nstate(const char *cfg_file, const char *temp_file)
{
#define OTELC_CTX_NAME_DEF(a,b)   b,
	static const char *nstate_msg[] = { OTELC_CTX_NAME_DEFINES };
#undef OTELC_CTX_NAME_DEF
	struct otelc_ctx  *ctx;
	char              *err = nullptr, msg[128];
	int                result = TEST_PASS;

	ctx = otelc_init(cfg_file, nullptr, &err);
	if (!nstates_are(ctx, OTELC_CTX_NAME_UNSET_DEFAULT, OTELC_CTX_NAME_UNSET_DEFAULT, OTELC_CTX_NAME_UNSET_DEFAULT))
		result = TEST_FAIL;
	if ((otelc_ctx_nstate_get(ctx, OTELC_SIGNAL_TRACES, msg, sizeof(msg)) != OTELC_CTX_NAME_UNSET_DEFAULT) || (strcmp(msg, nstate_msg[OTELC_CTX_NAME_UNSET_DEFAULT]) != 0))
		result = TEST_FAIL;
	if ((otelc_ctx_nstate_get(nullptr, OTELC_SIGNAL_TRACES, msg, sizeof(msg)) != OTELC_RET_ERROR) || (strcmp(msg, OTEL_ERROR_MSG_INVALID_CTX) != 0))
		result = TEST_FAIL;
	if ((otelc_ctx_nstate_get(ctx, OTELC_SIGNAL_MAX, msg, sizeof(msg)) != OTELC_RET_ERROR) || (strcmp(msg, OTEL_ERROR_MSG_INVALID_SIG) != 0))
		result = TEST_FAIL;
	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	ctx = otelc_init(cfg_file, "speed_test", &err);
	if (!nstates_are(ctx, OTELC_CTX_NAME_FOUND, OTELC_CTX_NAME_FOUND, OTELC_CTX_NAME_FOUND))
		result = TEST_FAIL;
	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	ctx = otelc_init(cfg_file, "missing", &err);
	if (!nstates_are(ctx, OTELC_CTX_NAME_DEFAULT, OTELC_CTX_NAME_DEFAULT, OTELC_CTX_NAME_DEFAULT))
		result = TEST_FAIL;
	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	ctx = otelc_init(temp_file, "missing", &err);
	if (!nstates_are(ctx, OTELC_CTX_NAME_FLAT, OTELC_CTX_NAME_ABSENT, OTELC_CTX_NAME_ABSENT))
		result = TEST_FAIL;
	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	ctx = otelc_init(temp_file, nullptr, &err);
	if (!nstates_are(ctx, OTELC_CTX_NAME_UNSET_FLAT, OTELC_CTX_NAME_ABSENT, OTELC_CTX_NAME_ABSENT))
		result = TEST_FAIL;
	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	test_report("otelc_init name states", result);
}


/***
 * NAME
 *   test_otelc_deinit_reinit - tests deinitialization and reinitialization
 *
 * SYNOPSIS
 *   static void test_otelc_deinit_reinit(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Verifies that a context produced by otelc_init() can be released with
 *   otelc_deinit() and that a fresh otelc_init() afterwards succeeds.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_deinit_reinit(const char *cfg_file)
{
	struct otelc_ctx *ctx;
	char             *err = nullptr;
	int               result = TEST_FAIL;

	ctx = otelc_init(cfg_file, DEFAULT_CTX_NAME, &err);
	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE_CLEAR(err);

	ctx = otelc_init(cfg_file, DEFAULT_CTX_NAME, &err);
	if (_nNULL(ctx))
		result = TEST_PASS;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);
	OTELC_SFREE(err);

	test_report("otelc_deinit + reinit", result);
}


/***
 * NAME
 *   test_otelc_cfg_validate - tests the initialization-free configuration check
 *
 * SYNOPSIS
 *   static void test_otelc_cfg_validate(const char *cfg_file, const char *temp_file, const char *path)
 *
 * ARGUMENTS
 *   cfg_file  - path to the YAML configuration file with named entries
 *   temp_file - path to the temporary YAML file with a flat traces section
 *   path      - path of a scratch YAML file the test writes and removes
 *
 * DESCRIPTION
 *   Verifies that otelc_cfg_validate() accepts the configurations that
 *   otelc_init() accepts: a named entry, an unset name served by 'default', a
 *   missing name that falls back to 'default', and the flat traces section of
 *   the temporary file with its other sections absent.  A missing file path,
 *   an unreadable file, a present section that matches neither the name nor
 *   'default' nor the flat layout, and an invalid handle_map_shards value must
 *   be rejected with an error message.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_cfg_validate(const char *cfg_file, const char *temp_file, const char *path)
{
	char *err = nullptr;
	int   result = TEST_PASS;

	if ((otelc_cfg_validate(cfg_file, DEFAULT_CTX_NAME, &err) != OTELC_RET_OK) || _nNULL(err))
		result = TEST_FAIL;
	if ((otelc_cfg_validate(cfg_file, nullptr, &err) != OTELC_RET_OK) || _nNULL(err))
		result = TEST_FAIL;
	if ((otelc_cfg_validate(cfg_file, "missing", &err) != OTELC_RET_OK) || _nNULL(err))
		result = TEST_FAIL;
	if ((otelc_cfg_validate(temp_file, "missing", &err) != OTELC_RET_OK) || _nNULL(err))
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(err);

	if ((otelc_cfg_validate(nullptr, DEFAULT_CTX_NAME, &err) != OTELC_RET_ERROR) || _NULL(err))
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(err);

	if ((otelc_cfg_validate("/nonexistent/otel-cfg.yml", DEFAULT_CTX_NAME, &err) != OTELC_RET_ERROR) || _NULL(err))
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(err);

	if (write_yaml_content(path, "signals:\n  traces:\n    other:\n      scope_name: other\n") == -1)
		result = TEST_FAIL;
	else if ((otelc_cfg_validate(path, "none", &err) != OTELC_RET_ERROR) || _NULL(err) || (strstr(err, "'traces' signal") == nullptr))
		result = TEST_FAIL;
	OTELC_SFREE_CLEAR(err);

	if (write_yaml_content(path, "handle_map_shards: 3\n") == -1)
		result = TEST_FAIL;
	else if ((otelc_cfg_validate(path, nullptr, &err) != OTELC_RET_ERROR) || _NULL(err))
		result = TEST_FAIL;
	OTELC_SFREE(err);

	(void)unlink(path);

	test_report("otelc_cfg_validate", result);
}


/***
 * NAME
 *   test_otelc_close_cfg - tests early release of the configuration document
 *
 * SYNOPSIS
 *   static void test_otelc_close_cfg(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Verifies that otelc_close_cfg() tolerates a NULL context, that closing the
 *   configuration document of a context is idempotent, that the recorded name
 *   states remain readable after the document is gone, that creating a signal
 *   against a closed configuration fails with an error message, and that the
 *   context is still released with otelc_deinit() afterwards.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_close_cfg(const char *cfg_file)
{
	struct otelc_ctx    *ctx;
	struct otelc_tracer *tracer;
	char                *err = nullptr;
	int                  result = TEST_PASS;

	otelc_close_cfg(nullptr);

	ctx = otelc_init(cfg_file, DEFAULT_CTX_NAME, &err);
	if (_NULL(ctx))
		result = TEST_FAIL;

	otelc_close_cfg(ctx);
	otelc_close_cfg(ctx);

	if (otelc_ctx_nstate_get(ctx, OTELC_SIGNAL_TRACES, nullptr, 0) != OTELC_CTX_NAME_FOUND)
		result = TEST_FAIL;

	tracer = otelc_tracer_create(ctx, &err);
	if (_nNULL(tracer) || _NULL(err))
		result = TEST_FAIL;

	otelc_deinit(&ctx, &tracer, nullptr, nullptr);
	OTELC_SFREE(err);

	test_report("otelc_close_cfg", result);
}


/* Number of invocations of the custom hooks registered by the shutdown test. */
static int test_shutdown_hook_calls = 0;


/***
 * NAME
 *   test_shutdown_ext_malloc - counting allocation callback for the shutdown test
 *
 * SYNOPSIS
 *   static void *test_shutdown_ext_malloc(size_t size)
 *
 * ARGUMENTS
 *   size - number of bytes to allocate
 *
 * DESCRIPTION
 *   Counts the invocation and forwards to malloc().  In the OTELC_DBG_MEM
 *   build the function takes the caller's function name and line number as
 *   leading arguments, matching the otelc_ext_malloc_t callback type.
 *
 * RETURN VALUE
 *   Returns the pointer returned by malloc().
 */
#ifdef OTELC_DBG_MEM
static void *test_shutdown_ext_malloc(const char *func __maybe_unused, int line __maybe_unused, size_t size)
#else
static void *test_shutdown_ext_malloc(size_t size)
#endif
{
	test_shutdown_hook_calls++;

	return malloc(size);
}


/***
 * NAME
 *   test_shutdown_ext_free - counting deallocation callback for the shutdown test
 *
 * SYNOPSIS
 *   static void test_shutdown_ext_free(void *ptr)
 *
 * ARGUMENTS
 *   ptr - pointer to the memory block to release
 *
 * DESCRIPTION
 *   Counts the invocation and forwards to free().  In the OTELC_DBG_MEM build
 *   the function takes the caller's function name and line number as leading
 *   arguments, matching the otelc_ext_free_t callback type.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
#ifdef OTELC_DBG_MEM
static void test_shutdown_ext_free(const char *func __maybe_unused, int line __maybe_unused, void *ptr)
#else
static void test_shutdown_ext_free(void *ptr)
#endif
{
	test_shutdown_hook_calls++;
	free(ptr);
}


/***
 * NAME
 *   test_shutdown_ext_thread_id - counting thread-ID callback for the shutdown test
 *
 * SYNOPSIS
 *   static int test_shutdown_ext_thread_id(void)
 *
 * ARGUMENTS
 *   This function takes no arguments.
 *
 * DESCRIPTION
 *   Counts the invocation, matching the otelc_ext_thread_id_t callback type.
 *
 * RETURN VALUE
 *   Always returns 0.
 */
static int test_shutdown_ext_thread_id(void)
{
	test_shutdown_hook_calls++;

	return 0;
}


/***
 * NAME
 *   test_shutdown_log_handler - counting SDK log handler for the shutdown test
 *
 * SYNOPSIS
 *   static void test_shutdown_log_handler(otelc_log_level_t level, const char *file, int line, const char *msg, const struct otelc_kv *attr, size_t attr_len, void *ctx)
 *
 * ARGUMENTS
 *   level    - the SDK internal log severity level
 *   file     - source file name where the log message originated
 *   line     - source line number where the log message originated
 *   msg      - log message text
 *   attr     - key-value attributes associated with the log message
 *   attr_len - number of elements in the attr array
 *   ctx      - opaque pointer to the invocation counter
 *
 * DESCRIPTION
 *   Counts the invocation in the int variable passed through ctx, matching
 *   the otelc_log_handler_cb_t callback type.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_shutdown_log_handler(otelc_log_level_t level __maybe_unused, const char *file __maybe_unused, int line __maybe_unused, const char *msg __maybe_unused, const struct otelc_kv *attr __maybe_unused, size_t attr_len __maybe_unused, void *ctx)
{
	(*OTEL_CAST_STATIC(int *, ctx))++;
}


/***
 * NAME
 *   test_otelc_lib_shutdown - tests the reset of the process-wide hooks
 *
 * SYNOPSIS
 *   static void test_otelc_lib_shutdown(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Registers counting external malloc, free, and thread-ID callbacks
 *   together with a counting SDK log handler, then calls otelc_lib_shutdown()
 *   twice to verify that the reset is idempotent.  A subsequent init/deinit
 *   cycle must succeed with the default hooks restored: the custom callbacks
 *   must not be invoked after the shutdown and the custom log handler must
 *   never fire.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_lib_shutdown(const char *cfg_file)
{
	struct otelc_ctx *ctx;
	char             *err = nullptr;
	int               result = TEST_PASS, log_calls = 0, hook_calls;

	otelc_ext_init(test_shutdown_ext_malloc, test_shutdown_ext_free, test_shutdown_ext_thread_id);
	otelc_log_set_handler(test_shutdown_log_handler, &log_calls, false);

	otelc_lib_shutdown();
	otelc_lib_shutdown();

	hook_calls = test_shutdown_hook_calls;

	ctx = otelc_init(cfg_file, DEFAULT_CTX_NAME, &err);
	if (_NULL(ctx))
		result = TEST_FAIL;

	otelc_deinit(&ctx, nullptr, nullptr, nullptr);

	if ((test_shutdown_hook_calls != hook_calls) || (log_calls != 0))
		result = TEST_FAIL;

	OTELC_SFREE(err);

	test_report("otelc_lib_shutdown", result);
}


#if defined(OTELC_USE_THREAD_SHARED_HANDLE) && !defined(OTELC_USE_STATIC_HANDLE)

/***
 * NAME
 *   span_map_shards_after_init - reports the shard count of a fresh span map
 *
 * SYNOPSIS
 *   static size_t span_map_shards_after_init(const char *cfg_file)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *
 * DESCRIPTION
 *   Creates a context from the configuration file and a tracer against it,
 *   which builds the process-wide span handle maps with the shard count in
 *   effect at that moment, reads the count back from the statistics string
 *   and tears both down again, so the maps are gone when the function returns.
 *
 * RETURN VALUE
 *   Returns the shard count of the span handle map, or 0 when the context, the
 *   tracer or the statistics string could not be produced.
 */
static size_t span_map_shards_after_init(const char *cfg_file)
{
	struct otelc_ctx    *ctx;
	struct otelc_tracer *tracer = nullptr;
	char                *err = nullptr, buffer[BUFSIZ] = "";
	size_t               total, buckets, retval = 0;

	ctx = otelc_init(cfg_file, nullptr, &err);
	if (_nNULL(ctx))
		tracer = otelc_tracer_create(ctx, &err);

	if (_nNULL(tracer)) {
		otelc_statistics(nullptr, buffer, sizeof(buffer));

		if (sscanf(buffer, "span:{ < %zu/%zu/%zu >", &total, &buckets, &retval) != 3)
			retval = 0;
	}

	otelc_deinit(&ctx, &tracer, nullptr, nullptr);
	OTELC_SFREE(err);

	return retval;
}


/***
 * NAME
 *   test_otelc_lib_shutdown_shards - tests the reset of the shard count latch
 *
 * SYNOPSIS
 *   static void test_otelc_lib_shutdown_shards(const char *cfg_file, const char *path)
 *
 * ARGUMENTS
 *   cfg_file - path to the YAML configuration file
 *   path     - path of a scratch YAML file the test writes and removes
 *
 * DESCRIPTION
 *   Verifies that the first otelc_init() call whose configuration carries a
 *   valid handle_map_shards key sets the shard count of the span handle maps,
 *   that a later call with a different value leaves the live setting alone, and
 *   that otelc_lib_shutdown() restores the compile-time default and lets the
 *   next call apply its value again.  A tracer create rebuilds the maps after
 *   every init, so the count in effect is read through otelc_statistics().  The
 *   configuration file carries no handle_map_shards key of its own.
 *
 * RETURN VALUE
 *   This function does not return a value.
 */
static void test_otelc_lib_shutdown_shards(const char *cfg_file, const char *path)
{
	int result = TEST_PASS;

	otelc_lib_shutdown();

	if (write_yaml_content(path, "handle_map_shards: 16\nsignals:\n  traces:\n    scope_name: shards\n") == -1)
		result = TEST_FAIL;
	else if (span_map_shards_after_init(path) != 16)
		result = TEST_FAIL;

	if (write_yaml_content(path, "handle_map_shards: 32\nsignals:\n  traces:\n    scope_name: shards\n") == -1)
		result = TEST_FAIL;
	else if (span_map_shards_after_init(path) != 16)
		result = TEST_FAIL;

	otelc_lib_shutdown();

	if (span_map_shards_after_init(path) != 32)
		result = TEST_FAIL;

	otelc_lib_shutdown();

	if (span_map_shards_after_init(cfg_file) != OTEL_HANDLE_MAP_SHARDS)
		result = TEST_FAIL;

	otelc_lib_shutdown();

	(void)unlink(path);

	test_report("otelc_lib_shutdown handle_map_shards", result);
}

#endif /* OTELC_USE_THREAD_SHARED_HANDLE && !OTELC_USE_STATIC_HANDLE */


/***
 * NAME
 *   main - program entry point
 *
 * SYNOPSIS
 *   int main(int argc, char **argv)
 *
 * ARGUMENTS
 *   argc - number of command-line arguments
 *   argv - array of command-line argument strings
 *
 * DESCRIPTION
 *   Creates a temporary YAML file, opens the YAML documents, runs all YAML
 *   parsing tests, and reports the results.
 *
 * RETURN VALUE
 *   Returns EX_OK if all tests pass, or EX_SOFTWARE if any test fails.
 */
int main(int argc, char **argv)
{
	OTEL_YAML_DOC *doc = nullptr;
	const char    *cfg_file;
	char          *otel_err = nullptr, temp_path[PATH_MAX], bad_path[PATH_MAX];
	int            retval;

	retval = test_init(argc, argv, "YAML tests", &cfg_file);
	if (retval >= 0)
		return retval;

	retval = EX_OK;

	/***
	 * Build the temporary YAML file path relative to the config file.
	 */
	{
		char *cfg_copy = OTELC_STRDUP(__func__, __LINE__, cfg_file), *dir;

		if (_NULL(cfg_copy)) {
			OTELC_LOG(stderr, "ERROR: strdup() failed");
			return EX_OSERR;
		}

		dir = dirname(cfg_copy);
		(void)snprintf(temp_path, sizeof(temp_path), "%s/%s", dir, TEMP_YAML_FILE);
		(void)snprintf(bad_path, sizeof(bad_path), "%s/%s", dir, TEMP_YAML_BAD_FILE);
		OTELC_SFREE(cfg_copy);
	}

	if (write_temp_yaml(temp_path) == -1) {
		OTELC_LOG(stderr, "ERROR: Unable to create temporary YAML file '%s'", temp_path);

		return EX_CANTCREAT;
	}

	OTELC_LOG(stdout, "Temp:   %s", temp_path);
	OTELC_LOG(stdout, "");

	/***
	 * yaml_open / yaml_close tests.
	 */
	OTELC_LOG(stdout, "[yaml_open / yaml_close]");
	test_yaml_open_valid(cfg_file);
	test_yaml_open_null();
	test_yaml_open_nonexistent();
	test_yaml_open_malformed(bad_path);
#ifndef HAVE_LIBFYAML_H
	test_yaml_open_duplicate_key(bad_path);
#endif
	test_yaml_close_valid(cfg_file);
	test_yaml_close_null();

	/***
	 * yaml_read tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_read]");
	test_yaml_read_valid(cfg_file);
	test_yaml_read_null();
	test_yaml_read_nonexistent();

	/***
	 * Open the temporary YAML file for structured tests.
	 */
	doc = yaml_open(temp_path, &otel_err);
	if (_NULL(doc)) {
		OTELC_LOG(stderr, "ERROR: %s", _NULL(otel_err) ? "Unable to open temp YAML" : otel_err);
		(void)unlink(temp_path);

		return test_done(EX_SOFTWARE, otel_err);
	}

	/***
	 * yaml_find tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_find]");
	test_yaml_find_existing(doc);
	test_yaml_find_nonexistent_mandatory(doc);
	test_yaml_find_nonexistent_optional(doc);
	test_yaml_find_empty_value(doc);
	test_yaml_find_null_doc();
	test_yaml_find_null_path(doc);

	/***
	 * yaml_is_sequence tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_is_sequence]");
	test_yaml_is_sequence_true(doc);
	test_yaml_is_sequence_false(doc);
	test_yaml_is_sequence_nonexistent(doc);

	/***
	 * yaml_get_sequence_len tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_get_sequence_len]");
	test_yaml_get_sequence_len_valid(doc);
	test_yaml_get_sequence_len_nonseq(doc);

	/***
	 * yaml_get_sequence_value tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_get_sequence_value]");
	test_yaml_get_sequence_value_valid(doc);
	test_yaml_get_sequence_value_oob(doc);
	test_yaml_get_sequence_value_negative(doc);

	/***
	 * yaml_get_sequence tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_get_sequence]");
	test_yaml_get_sequence_valid(doc);
	test_yaml_get_sequence_empty_value(doc);

	/***
	 * yaml_find_sequence tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_find_sequence]");
	test_yaml_find_sequence_valid(doc);

	/***
	 * yaml_get_node tests (name-based).
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_get_node (name)]");
	test_yaml_get_node_from_name_str(doc);
	test_yaml_get_node_from_name_bool(doc);
	test_yaml_get_node_from_name_int64(doc);
	test_yaml_get_node_from_name_double(doc);
	test_yaml_get_node_from_name_multi(doc);
	test_yaml_get_node_mandatory_missing(doc);
	test_yaml_get_node_optional_missing(doc);
	test_yaml_get_node_empty_num(doc);
	test_yaml_get_node_invalid_bool(doc);
	test_yaml_get_node_int64_out_of_range(doc);
	test_yaml_get_node_int64_sub(doc);
	test_yaml_get_node_int64_sub_out_of_range(doc);
	test_yaml_get_node_double_out_of_range(doc);

	/***
	 * yaml_get_node tests (path-based).
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_get_node (path)]");
	test_yaml_get_node_str(doc);

	/***
	 * yaml_resolve_prefix tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[yaml_resolve_prefix]");
	test_yaml_resolve_prefix_named(doc);
	test_yaml_resolve_prefix_fallback(doc);
	test_yaml_resolve_prefix_flat(doc);
	test_yaml_resolve_prefix_none(doc);
	test_yaml_resolve_prefix_null_name(doc);
	test_yaml_resolve_prefix_invalid_args(doc);

	yaml_close(&doc);

	/***
	 * otelc_init / otelc_deinit tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[otelc_init / otelc_deinit]");
	test_otelc_init_valid(cfg_file);
	test_otelc_init_null_file();
	test_otelc_init_null_name(cfg_file);
	test_otelc_init_percent_name(cfg_file);
	test_otelc_init_nstate(cfg_file, temp_path);
	test_otelc_deinit_reinit(cfg_file);

	/***
	 * otelc_cfg_validate tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[otelc_cfg_validate]");
	test_otelc_cfg_validate(cfg_file, temp_path, bad_path);

	/***
	 * otelc_close_cfg / otelc_lib_shutdown tests.
	 */
	OTELC_LOG(stdout, "");
	OTELC_LOG(stdout, "[otelc_close_cfg / otelc_lib_shutdown]");
	test_otelc_close_cfg(cfg_file);
	test_otelc_lib_shutdown(cfg_file);
#if defined(OTELC_USE_THREAD_SHARED_HANDLE) && !defined(OTELC_USE_STATIC_HANDLE)
	test_otelc_lib_shutdown_shards(cfg_file, bad_path);
#endif

	(void)unlink(temp_path);

	return test_done(retval, otel_err);
}

/*
 * Local variables:
 *  c-indent-level: 8
 *  c-basic-offset: 8
 * End:
 *
 * vi: noexpandtab shiftwidth=8 tabstop=8
 */
