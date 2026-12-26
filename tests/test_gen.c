#include <c_assert.h>
#include <flint_test_utils.h>

#include <stdlib.h>
#include <string.h>

int main(void) {
	enable_ansi_colors();

	char flint_path[PATH_BUF_SIZE];
	TEST_ASSERT(
		setup_mixed_fixture("flint_test_gen", flint_path, sizeof(flint_path)),
		"setup fixture for gen test", "failed to create fixture");
	if (test_failures > 0) {
		TEST_EXIT();
	}

	char *gen_cmd[] = {flint_path, "gen", NULL};
	TEST_ASSERT(run_cmd(gen_cmd, NULL) == 0, "flint gen",
				"command returned non-zero");

	char *compile_cmds = read_file("compile_commands.json");
	TEST_ASSERT(compile_cmds != NULL, "read compile_commands.json",
				"file missing or unreadable");

	if (compile_cmds != NULL) {
		const char *expected_sources[] = {"cpp/answer.cc", "asm/plain.s",
										  "preprocessed/expanded.S",
										  "extra/sum.cxx"};
		for (size_t i = 0;
			 i < sizeof(expected_sources) / sizeof(expected_sources[0]); i++) {
			TEST_ASSERT(contains_source_path(compile_cmds, expected_sources[i]),
						expected_sources[i],
						"missing from compile_commands.json");
		}
		TEST_ASSERT(strstr(compile_cmds, "test_answer.cc") == NULL,
					"exclude test_answer.cc from application",
					"test file included in compile_commands.json");
		free(compile_cmds);
	}

	TEST_EXIT();
}
