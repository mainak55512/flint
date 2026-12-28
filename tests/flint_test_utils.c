#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include <flint_test_utils.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

static char orig_cwd[PATH_BUF_SIZE];
static char project_dir[PATH_BUF_SIZE];
static bool project_created = false;

void enable_ansi_colors(void) {
#if defined(_WIN32)
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	if (hOut != INVALID_HANDLE_VALUE) {
		DWORD mode = 0;
		if (GetConsoleMode(hOut, &mode)) {
			SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
		}
	}
#endif
}

static bool get_cwd(char *buf, size_t size) {
#if defined(_WIN32)
	return _getcwd(buf, (int)size) != NULL;
#else
	return getcwd(buf, size) != NULL;
#endif
}

static bool change_dir(const char *path) {
#if defined(_WIN32)
	return _chdir(path) == 0;
#else
	return chdir(path) == 0;
#endif
}

static bool make_dir(const char *path) {
#if defined(_WIN32)
	return _mkdir(path) == 0 || errno == EEXIST;
#else
	return mkdir(path, 0755) == 0 || errno == EEXIST;
#endif
}

static int remove_tree(const char *path) {
#if defined(_WIN32)
	DWORD attr = GetFileAttributesA(path);
	if (attr == INVALID_FILE_ATTRIBUTES) {
		DWORD err = GetLastError();
		return (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND)
				   ? 0
				   : -1;
	}

	if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) {
		SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
		return DeleteFileA(path) ? 0 : -1;
	}

	char pattern[PATH_BUF_SIZE];
	int n = snprintf(pattern, sizeof(pattern), "%s\\*", path);
	if (n < 0 || (size_t)n >= sizeof(pattern)) {
		return -1;
	}

	WIN32_FIND_DATAA ffd;
	HANDLE hFind = FindFirstFileA(pattern, &ffd);
	if (hFind == INVALID_HANDLE_VALUE) {
		return -1;
	}

	do {
		if (strcmp(ffd.cFileName, ".") == 0 ||
			strcmp(ffd.cFileName, "..") == 0) {
			continue;
		}
		char child[PATH_BUF_SIZE];
		int cn = snprintf(child, sizeof(child), "%s\\%s", path, ffd.cFileName);
		if (cn < 0 || (size_t)cn >= sizeof(child)) {
			FindClose(hFind);
			return -1;
		}
		if (remove_tree(child) != 0) {
			FindClose(hFind);
			return -1;
		}
	} while (FindNextFileA(hFind, &ffd));

	FindClose(hFind);
	return RemoveDirectoryA(path) ? 0 : -1;
#else
	struct stat st;
	if (lstat(path, &st) != 0) {
		return (errno == ENOENT) ? 0 : -1;
	}

	if (!S_ISDIR(st.st_mode)) {
		return unlink(path);
	}

	DIR *dir = opendir(path);
	if (!dir) {
		return -1;
	}

	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 ||
			strcmp(entry->d_name, "..") == 0) {
			continue;
		}
		char child[PATH_BUF_SIZE];
		int n = snprintf(child, sizeof(child), "%s/%s", path, entry->d_name);
		if (n < 0 || (size_t)n >= sizeof(child)) {
			closedir(dir);
			return -1;
		}
		if (remove_tree(child) != 0) {
			closedir(dir);
			return -1;
		}
	}

	closedir(dir);
	return rmdir(path);
#endif
}

static void cleanup_fixture(void) {
	if (!project_created) {
		return;
	}
	if (orig_cwd[0] != '\0') {
		(void)change_dir(orig_cwd);
	}
	(void)remove_tree(project_dir);
}

static bool write_file(const char *path, const char *content) {
	FILE *fp = fopen(path, "wb");
	if (!fp) {
		return false;
	}
	size_t len = strlen(content);
	bool ok = (fwrite(content, 1, len, fp) == len);
	if (fclose(fp) != 0) {
		ok = false;
	}
	return ok;
}

bool setup_mixed_fixture(const char *test_dir_name, char *flint_path,
						 size_t flint_path_size) {
	if (!get_cwd(orig_cwd, sizeof(orig_cwd))) {
		return false;
	}

	int n1 = snprintf(flint_path, flint_path_size, "%s%cbuild%cflint%s",
					  orig_cwd, PATH_SEP, PATH_SEP, EXE_EXT);
	int n2 = snprintf(project_dir, sizeof(project_dir), "%s%c%s", orig_cwd,
					  PATH_SEP, test_dir_name);
	if (n1 <= 0 || (size_t)n1 >= flint_path_size || n2 <= 0 ||
		(size_t)n2 >= sizeof(project_dir)) {
		return false;
	}

	atexit(cleanup_fixture);

	if (!make_dir(project_dir)) {
		return false;
	}
	project_created = true;

	if (!change_dir(project_dir)) {
		return false;
	}

	const char *dirs[] = {"src", "cpp",			 "extra",
						  "asm", "preprocessed", "tests"};
	for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
		if (!make_dir(dirs[i])) {
			return false;
		}
	}

	return write_file("composition.json",
					  "{\n"
					  "    \"project_name\": \"mixed\",\n"
					  "    \"project_language\": \"c\",\n"
					  "    \"compiler_path\": \"cc\",\n"
					  "    \"entry_point\": \"src/main.c\",\n"
					  "    \"version\": \"1\",\n"
					  "    \"executable\": true,\n"
					  "    \"exclude_dirs\": [\"build\"]\n"
					  "}\n") &&
		   write_file("src/main.c",
					  "int answer(void);\n"
					  "int main(void) { return answer() != 42; }\n") &&
		   write_file("extra/sum.cxx",
					  "int sum(int a, int b) { return a + b; }\n") &&
		   write_file(
			   "cpp/answer.cc",
			   "extern const unsigned char left __asm__(\"flint_left\");\n"
			   "extern const unsigned char right __asm__(\"flint_right\");\n"
			   "int sum(int, int);\n"
			   "extern \"C\" int answer() { return sum(left, right); }\n") &&
		   write_file("asm/plain.s", ".data\n"
									 ".globl flint_left\n"
									 "flint_left: .byte 19\n") &&
		   write_file("preprocessed/expanded.S",
					  "#define VALUE 23\n"
					  ".data\n"
					  ".globl flint_right\n"
					  "flint_right: .byte VALUE\n") &&
		   write_file("tests/test_answer.cc",
					  "#include <stdio.h>\n"
					  "extern \"C\" int answer();\n"
					  "int main() {\n"
					  "    if (answer() != 42) return 1;\n"
					  "    puts(\"test_answer passed\");\n"
					  "    return 0;\n"
					  "}\n");
}

char *read_file(const char *path) {
	FILE *fp = fopen(path, "rb");
	if (!fp) {
		return NULL;
	}
	if (fseek(fp, 0, SEEK_END) != 0) {
		fclose(fp);
		return NULL;
	}
	long size = ftell(fp);
	if (size < 0) {
		fclose(fp);
		return NULL;
	}
	rewind(fp);

	char *buf = malloc((size_t)size + 1);
	if (!buf) {
		fclose(fp);
		return NULL;
	}
	if (size > 0 && fread(buf, 1, (size_t)size, fp) != (size_t)size) {
		free(buf);
		fclose(fp);
		return NULL;
	}
	buf[size] = '\0';
	fclose(fp);
	return buf;
}

int run_cmd(char *const argv[], const char *stdout_path) {
#if defined(_WIN32)
	char cmdline[PATH_BUF_SIZE * 2];
	size_t pos = 0;
	cmdline[0] = '\0';

	for (size_t i = 0; argv[i] != NULL; i++) {
		int n = snprintf(cmdline + pos, sizeof(cmdline) - pos, "%s\"%s\"",
						 (i > 0 ? " " : ""), argv[i]);
		if (n < 0 || (size_t)n >= sizeof(cmdline) - pos) {
			return -1;
		}
		pos += (size_t)n;
	}

	STARTUPINFOA si;
	PROCESS_INFORMATION pi;
	ZeroMemory(&si, sizeof(si));
	ZeroMemory(&pi, sizeof(pi));
	si.cb = sizeof(si);

	SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};

	HANDLE hNull =
		CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
					&sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hNull == INVALID_HANDLE_VALUE) {
		return -1;
	}

	HANDLE hOut = INVALID_HANDLE_VALUE;
	if (stdout_path != NULL) {
		hOut = CreateFileA(stdout_path, GENERIC_WRITE,
						   FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
						   CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hOut == INVALID_HANDLE_VALUE) {
			CloseHandle(hNull);
			return -1;
		}
	}

	si.dwFlags |= STARTF_USESTDHANDLES;
	si.hStdOutput = (hOut != INVALID_HANDLE_VALUE) ? hOut : hNull;
	si.hStdError = hNull;
	si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

	BOOL ok = CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, 0, NULL, NULL,
							 &si, &pi);
	if (!ok) {
		CloseHandle(hNull);
		if (hOut != INVALID_HANDLE_VALUE) {
			CloseHandle(hOut);
		}
		return -1;
	}

	WaitForSingleObject(pi.hProcess, INFINITE);

	DWORD exit_code = 1;
	GetExitCodeProcess(pi.hProcess, &exit_code);

	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	CloseHandle(hNull);
	if (hOut != INVALID_HANDLE_VALUE) {
		CloseHandle(hOut);
	}

	return (int)exit_code;
#else
	pid_t pid = fork();
	if (pid < 0) {
		return -1;
	}

	if (pid == 0) {
		int devnull = open("/dev/null", O_WRONLY);
		if (devnull < 0) {
			_exit(127);
		}

		if (dup2(devnull, STDERR_FILENO) < 0) {
			close(devnull);
			_exit(127);
		}

		if (stdout_path != NULL) {
			int fd = open(stdout_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			if (fd < 0) {
				close(devnull);
				_exit(127);
			}
			if (dup2(fd, STDOUT_FILENO) < 0) {
				close(fd);
				close(devnull);
				_exit(127);
			}
			close(fd);
		} else {
			if (dup2(devnull, STDOUT_FILENO) < 0) {
				close(devnull);
				_exit(127);
			}
		}

		close(devnull);
		execv(argv[0], argv);
		_exit(127);
	}

	int status = 0;
	if (waitpid(pid, &status, 0) < 0) {
		return -1;
	}
	if (!WIFEXITED(status)) {
		return -1;
	}
	return WEXITSTATUS(status);
#endif
}

bool contains_source_path(const char *json, const char *rel_path) {
	if (strstr(json, rel_path) != NULL) {
		return true;
	}
	char escaped[PATH_BUF_SIZE];
	size_t j = 0;
	for (size_t i = 0; rel_path[i] != '\0' && j + 2 < sizeof(escaped); i++) {
		if (rel_path[i] == '/') {
			escaped[j++] = '\\';
			escaped[j++] = '\\';
		} else {
			escaped[j++] = rel_path[i];
		}
	}
	escaped[j] = '\0';
	return strstr(json, escaped) != NULL;
}

bool has_exact_line(const char *text, const char *expected) {
	size_t expected_len = strlen(expected);
	const char *p = text;

	while (*p != '\0') {
		const char *nl = strchr(p, '\n');
		size_t line_len = nl ? (size_t)(nl - p) : strlen(p);

		if (line_len > 0 && p[line_len - 1] == '\r') {
			line_len--;
		}
		if (line_len == expected_len &&
			memcmp(p, expected, expected_len) == 0) {
			return true;
		}
		if (!nl) {
			break;
		}
		p = nl + 1;
	}
	return false;
}
