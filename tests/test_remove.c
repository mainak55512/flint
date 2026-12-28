#include <c_assert.h>
#include <flint.h>
#include <flint_test_utils.h>

#include <stdio.h>

int main(void) {
	enable_ansi_colors();

	char flint_path[PATH_BUF_SIZE];
	TEST_ASSERT(setup_mixed_fixture("flint_test_remove", flint_path,
									sizeof(flint_path)),
				"setup fixture for remove test", "failed to create fixture");
	if (test_failures > 0) {
		TEST_EXIT();
	}

	char *add_cmd[] = {flint_path, "add", "cherts:arena", NULL};
	run_cmd(add_cmd, NULL);
	TEST_ASSERT(directory_exists("deps/arena"),
				"flint remove -> library exists",
				"failed to store library locally");
	char *remove_cmd[] = {flint_path, "remove", "arena", NULL};
	run_cmd(remove_cmd, NULL);

	TEST_ASSERT(!directory_exists("deps/arena"),
				"flint remove -> library removed", "failed to remove library");

	TEST_EXIT();
}
