#include <c_assert.h>
#include <flint_test_utils.h>

#include <stdio.h>

int main(void) {
	enable_ansi_colors();

	char flint_path[PATH_BUF_SIZE];
	TEST_ASSERT(
		setup_mixed_fixture("flint_test_build", flint_path, sizeof(flint_path)),
		"setup fixture for build test", "failed to create fixture");
	if (test_failures > 0) {
		TEST_EXIT();
	}

	char *build_cmd[] = {flint_path, "build", NULL};
	TEST_ASSERT(run_cmd(build_cmd, NULL) == 0, "flint build", "build failed");

	char mixed_bin[64];
	snprintf(mixed_bin, sizeof(mixed_bin), ".%cbuild%cmixed%s", PATH_SEP,
			 PATH_SEP, EXE_EXT);
	char *mixed_cmd[] = {mixed_bin, NULL};
	TEST_ASSERT(run_cmd(mixed_cmd, NULL) == 0, "run built mixed binary",
				"executable returned non-zero");

	TEST_EXIT();
}
