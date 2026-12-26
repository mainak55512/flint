#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stdbool.h>
#include <stddef.h>

#if defined(_WIN32)
#define PATH_BUF_SIZE 4096
#define EXE_EXT ".exe"
#define PATH_SEP '\\'
#else
#define PATH_BUF_SIZE 4096
#define EXE_EXT ""
#define PATH_SEP '/'
#endif

void enable_ansi_colors(void);
bool setup_mixed_fixture(const char *test_dir_name, char *flint_path,
						 size_t flint_path_size);

int run_cmd(char *const argv[], const char *stdout_path);
char *read_file(const char *path);
bool contains_source_path(const char *json, const char *rel_path);
bool has_exact_line(const char *text, const char *expected);

#endif
