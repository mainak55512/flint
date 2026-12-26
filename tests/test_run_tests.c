#include <c_assert.h>
#include <flint_test_utils.h>

#include <stdlib.h>

int main(void) {
	enable_ansi_colors();

	char flint_path[PATH_BUF_SIZE];
	TEST_ASSERT(
		setup_mixed_fixture("flint_test_run", flint_path, sizeof(flint_path)),
		"setup fixture for flint test", "failed to create fixture");
	if (test_failures > 0) {
		TEST_EXIT();
	}

	char *build_cmd[] = {flint_path, "build", NULL};
	TEST_ASSERT(run_cmd(build_cmd, NULL) == 0, "flint build before test",
				"build failed");

	char *test_cmd[] = {flint_path, "test", NULL};
	TEST_ASSERT(run_cmd(test_cmd, "test.log") == 0, "flint test",
				"test command returned non-zero");

	char *test_log = read_file("test.log");
	TEST_ASSERT(test_log != NULL, "read test.log",
				"test.log missing or unreadable");

	if (test_log != NULL) {
		TEST_ASSERT(has_exact_line(test_log, "test_answer passed"),
					"verify test_answer output",
					"expected line 'test_answer passed' not found in test.log");
		free(test_log);
	}

	TEST_EXIT();
}
