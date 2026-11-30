#include "cstring.h"
#include <flint.h>

typedef struct {
	String *test_files;
	String *other_files;
} TestFiles;

TestFiles collect_test_files(Arena *str_arena, String *path,
							 String *entry_point, String *type) {
	TestFiles result = {
		.test_files = string_from(str_arena, ""),
		.other_files = string_from(str_arena, ""),
	};

	String *ext_1 = string_from(str_arena, ".c");
	String *ext_2 = string_from(str_arena, ".cpp");
	String *ext_3 = NULL;

	char sep[2] = {'\n', '\0'};

	if (STR_CMP(string(type), "static") == 0) {
		sep[0] = ' ';
		ext_1 = string_from(str_arena, ".a");
		ext_2 = string_from(str_arena, ".lib");
	} else if (STR_CMP(string(type), "dyn") == 0) {
		sep[0] = ' ';
		ext_1 = string_from(str_arena, ".so");
		ext_2 = string_from(str_arena, ".dll");
		ext_3 = string_from(str_arena, ".dylib");
	} else if (STR_CMP(string(type), "header") == 0) {
		sep[0] = '\n';
		ext_1 = string_from(str_arena, ".h");
		ext_2 = string_from(str_arena, ".hpp");
		ext_3 = string_from(str_arena, ".h.in");
	}

#if defined(_WIN32)
	WIN32_FIND_DATAA find_data;
	String *search_pattern =
		string_concat_cstr(str_arena, 2, string(path), "/*");
	HANDLE hFind = FindFirstFileA(string(search_pattern), &find_data);

	if (hFind != INVALID_HANDLE_VALUE) {
		do {
			const char *d_name = find_data.cFileName;
#else
	DIR *dir = opendir(string(path));
	struct dirent *entry;

	if (dir != NULL) {
		while ((entry = readdir(dir)) != NULL) {
			const char *d_name = entry->d_name;
#endif
			if (STR_CMP(d_name, ".") == 0 || STR_CMP(d_name, "..") == 0) {
				continue;
			}
			size_t name_len = strlen(d_name);
			const char *dot = strrchr(d_name, '.');
			const char *matched_name = d_name;
			char header_name[256];

			bool match = (dot != NULL && (STR_CMP(dot, string(ext_1)) == 0 ||
										  STR_CMP(dot, string(ext_2)) == 0));

			if (!match && ext_3 != NULL) {
				if (STR_CMP(string(type), "header") == 0) {
					size_t ext3_len = string_len(ext_3);
					if (name_len >= ext3_len &&
						STR_CMP(d_name + name_len - ext3_len, string(ext_3)) ==
							0) {
						match = true;
						size_t target_len = name_len - 3;

						if (target_len < sizeof(header_name)) {
							strncpy(header_name, d_name, target_len);
							header_name[target_len] = '\0';
						} else {
							strncpy(header_name, d_name,
									sizeof(header_name) - 1);
							header_name[sizeof(header_name) - 1] = '\0';
						}

						char *in_path = string(string_concat_cstr(
							str_arena, 3, string(path), "/", d_name));
						char *out_path = string(string_concat_cstr(
							str_arena, 3, string(path), "/", header_name));
						gen_header_from_tmpl(in_path, out_path);
						matched_name = header_name;
					}
				} else if (dot != NULL && STR_CMP(dot, string(ext_3)) == 0) {
					match = true;
				}
			}

			const char *entry_file =
				get_filename_without_path(string(entry_point));
			bool is_entry_file = STR_CMP(matched_name, entry_file) == 0;

			if (match && !is_entry_file) {
				String **target = (strncmp(matched_name, "test_", 5) == 0)
									  ? &result.test_files
									  : &result.other_files;

				if (string_len(*target) > 0) {
					*target =
						string_concat_cstr(str_arena, 2, string(*target), sep);
				}

				*target = string_concat_cstr(str_arena, 4, string(*target),
											 string(path), "/", matched_name);
			}
#if defined(_WIN32)
		} while (FindNextFileA(hFind, &find_data) != 0);
		FindClose(hFind);
	}
#else
		}
		closedir(dir);
	}
#endif

	return result;
}

void get_test_files_vec(Config *conf, Vector(const char *) src_arr,
						Vector(char *) test_files, Vector(char *) other_files,
						String *cwd, String *entry_point, String *file_type) {
	for (int i = 0; i < length(src_arr); i++) {
		TestFiles collected = collect_test_files(
			conf->arena, string_from(conf->arena, at(src_arr, i)), entry_point,
			file_type);

		Vector(String *) test_temp_arr = remove_excludes(
			conf->arena, string_split_lines(conf->arena, collected.test_files),
			conf->excludes);

		for (int j = 0; j < length(test_temp_arr); j++) {
			char *elem = string(at(test_temp_arr, j));
			if (STR_CMP(elem, "") != 0) {
				append(test_files, elem);
			}
		}

		Vector(String *) other_temp_arr = remove_excludes(
			conf->arena, string_split_lines(conf->arena, collected.other_files),
			conf->excludes);

		for (int j = 0; j < length(other_temp_arr); j++) {
			char *elem = string(at(other_temp_arr, j));
			if (STR_CMP(elem, "") != 0) {
				append(other_files, elem);
			}
		}
	}
}

void get_test_src_vec(Config *conf, Vector(const char *) src_arr,
					  Vector(char *) test_files, Vector(char *) other_files,
					  String *entry_point, String *cwd) {
	get_test_files_vec(conf, src_arr, test_files, other_files, cwd, entry_point,
					   string_from(conf->arena, "src"));
}

void get_test_header_vec(Config *conf, Vector(const char *) src_arr,
						 Vector(char *) test_files, Vector(char *) other_files,
						 String *entry_point, String *cwd) {
	get_test_files_vec(conf, src_arr, test_files, other_files, cwd, entry_point,
					   string_from(conf->arena, "header"));
}

void get_test_stat_lib_vec(Config *conf, Vector(const char *) src_arr,
						   Vector(char *) test_files,
						   Vector(char *) other_files, String *entry_point,
						   String *cwd) {
	get_test_files_vec(conf, src_arr, test_files, other_files, cwd, entry_point,
					   string_from(conf->arena, "static"));
}

void get_test_shared_lib_vec(Config *conf, Vector(const char *) src_arr,
							 Vector(char *) test_files,
							 Vector(char *) other_files, String *entry_point,
							 String *cwd) {
	get_test_files_vec(conf, src_arr, test_files, other_files, cwd, entry_point,
					   string_from(conf->arena, "dyn"));
}

flint_res_string_t build_test(Config *conf) {
	String *output = NULL;
	flint_err_t build_test_status = FLINT_OK;
	int mkdir_err = 0, create_append_err = 0, cmd_err = 0;

	flint_err_t config_read_status =
		read_flint_composition("composition.json", conf);
	if (config_read_status != FLINT_OK) {
		flint_error("Build project", config_read_status);
		build_test_status = config_read_status;
		goto CLEANUP;
	}
	flint_res_string_t archiever = get_archiever(conf->arena);
	if (archiever.err != FLINT_OK) {
		flint_error("Build project", FLINT_ERR_ARCHIVER_UNAVAILABLE);
		build_test_status = FLINT_ERR_ARCHIVER_UNAVAILABLE;
		goto CLEANUP;
	}

	Vector(const char *) header_arr = vector_init(conf->arena);
	Vector(const char *) src_arr = vector_init(conf->arena);
	Vector(const char *) static_lib_arr = vector_init(conf->arena);
	Vector(const char *) shared_lib_arr = vector_init(conf->arena);

	Vector(char *) header_vec = vector_init(conf->arena);
	Vector(char *) src_file_arr = vector_init(conf->arena);
	Vector(char *) stat_file_arr = vector_init(conf->arena);
	Vector(char *) shared_file_arr = vector_init(conf->arena);
	Vector(char *) test_file_arr = vector_init(conf->arena);

	build_test_status = traverse_dir(conf->arena, string_from(conf->arena, "."),
									 src_arr, header_arr, static_lib_arr,
									 shared_lib_arr, conf->exclude_dirs);

	if (build_test_status != FLINT_OK) {
		flint_error("Build project", build_test_status);
		goto CLEANUP;
	}

	set_add(src_arr, "tests");
	set_add(header_arr, "tests");

	for (int i = 0; i < length(conf->exclude_exception); i++) {
		char *raw_entry = string(at(conf->exclude_exception, i));
		char *excluded = NULL;

		if (!is_platform_element(raw_entry, &excluded) || excluded[0] == '\0') {
			continue;
		}

		set_add(src_arr, excluded);
		set_add(header_arr, excluded);
	}
	mkdir_err = MAKE_DIR("build_test");
	if (mkdir_err && errno != EEXIST) {
		flint_error("Test build", FLINT_ERR_MKDIR);
		build_test_status = FLINT_ERR_MKDIR;
		goto CLEANUP;
	}

	mkdir_err = MAKE_DIR("./build_test/.cache");
	if (mkdir_err && errno != EEXIST) {
		flint_error("Test build", FLINT_ERR_MKDIR);
		build_test_status = FLINT_ERR_MKDIR;
		goto CLEANUP;
	}

	String *cwd = get_current_working_dir(conf->arena);
	Vector(String *) header_flags = vector_init(conf->arena);
	for (int i = 0; i < length(header_arr); i++) {
		append(header_flags, string_concat_cstr(conf->arena, 3, "\"-I./",
												at(header_arr, i), "\""));
	}
	String *headers = length(header_flags) > 0
						  ? string_join(conf->arena, header_flags, "\n")
						  : string_from(conf->arena, "");

	get_test_header_vec(conf, header_arr, test_file_arr, header_vec,
						conf->entry_point, cwd);
	get_test_src_vec(conf, src_arr, test_file_arr, src_file_arr,
					 conf->entry_point, cwd);
	get_test_stat_lib_vec(conf, static_lib_arr, test_file_arr, stat_file_arr,
						  conf->entry_point, cwd);
	get_test_shared_lib_vec(conf, shared_lib_arr, test_file_arr,
							shared_file_arr, conf->entry_point, cwd);

	// printf("Test files:\n");
	// for (int i = 0; i < length(test_file_arr); i++) {
	// 	printf("%s\n", at(test_file_arr, i));
	// }

	// printf("Other files:\n");
	// for (int i = 0; i < length(src_file_arr); i++) {
	// 	printf("%s\n", at(src_file_arr, i));
	// }

	String *stat_lib = NULL;
	char *ar_tool = string(archiever.value);

	if (length(stat_file_arr) == 0) {
		if (directory_exists("./static")) {
			String *static_libs = collect_files(
				conf->arena,
				string_concat_cstr(conf->arena, 2, string(cwd), "/static"),
				string_from(conf->arena, "static"));
			stat_lib = string_trim(conf->arena, static_libs);
			if (string_len(stat_lib) > 0) {
#if defined(_WIN32)
				char *win_stat_lib =
					string(string_clone(conf->arena, stat_lib));
				for (char *p = win_stat_lib; *p; p++) {
					if (*p == '/')
						*p = '\\';
				}
				cmd_err = system(string(string_concat_cstr(
					conf->arena, 5,
					"cd /d \".\\build_test\\.cache\" && for %f in (",
					win_stat_lib, ") do ", ar_tool, " x \"%f\"")));
#else
				cmd_err = system(string(string_concat_cstr(
					conf->arena, 5, "for f in ", string(stat_lib),
					"; do (cd ./build_test/.cache && ", ar_tool,
					" x \"$f\"); done")));
#endif
				if (cmd_err) {
					flint_error("Build project", FLINT_ERR_CMD_EXECUTION);
					build_test_status = FLINT_ERR_CMD_EXECUTION;
					goto CLEANUP;
				}
			}
		}
	} else {
		for (int i = 0; i < length(stat_file_arr); i++) {
#if defined(_WIN32)
			cmd_err = system(string(string_concat_cstr(
				conf->arena, 7, "cd /d \"./build_test/.cache\" && ", ar_tool,
				" x \"", string(cwd), "/", at(stat_file_arr, i), "\"")));
#else
			cmd_err = system(string(string_concat_cstr(
				conf->arena, 7, "(cd ./build_test/.cache && ", ar_tool, " x \"",
				string(cwd), "/", at(stat_file_arr, i), "\")")));
#endif
			if (cmd_err) {
				flint_error("Build project", FLINT_ERR_CMD_EXECUTION);
				build_test_status = FLINT_ERR_CMD_EXECUTION;
				goto CLEANUP;
			}
		}
	}

	String *shared_lib = NULL;
	if (length(shared_file_arr) == 0) {
		if (directory_exists("./shared")) {
			String *shared_libs = collect_files(
				conf->arena,
				string_concat_cstr(conf->arena, 2, string(cwd), "/shared"),
				string_from(conf->arena, "dyn"));
			shared_lib = string_trim(conf->arena, shared_libs);
		}
	} else {
		Vector(String *) quoted_shared = vector_init(conf->arena);
		for (int i = 0; i < length(shared_file_arr); i++) {
			append(quoted_shared,
				   string_concat_cstr(conf->arena, 3, "\"",
									  at(shared_file_arr, i), "\""));
		}
		shared_lib = string_join(conf->arena, quoted_shared, " ");
	}
	const char *shared_lib_str = shared_lib ? string(shared_lib) : "";

#if defined(_WIN32)
	const char *base_compile_flags = "-c\n-MMD\n-MP\n";
#else
	const char *base_compile_flags = "-c\n-fPIC\n-MMD\n-MP\n";
#endif

	String *response_content = string_concat_cstr(
		conf->arena, 4, base_compile_flags, string(headers), "\n",
		string(join_vec_to_str(conf->arena, conf->flags, "\n")));

	String *lib_links = join_vec_to_str(conf->arena, conf->lib_links, "\n");

	create_append_err = create_append_file("./build_test/.cache/compile.rsp",
										   string(response_content));
	if (create_append_err) {
		flint_error("Build project", FLINT_ERR_MKFILE);
		build_test_status = FLINT_ERR_MKFILE;
		goto CLEANUP;
	}

	create_append_err = create_append_file("./build_test/.cache/lib_links.rsp",
										   string(lib_links));
	if (create_append_err) {
		flint_error("Build project", FLINT_ERR_MKFILE);
		build_test_status = FLINT_ERR_MKFILE;
		goto CLEANUP;
	}

	Vector(String *) obj_files_vec = vector_init(conf->arena);
	for (int i = 0; i < length(src_file_arr); i++) {
		char *full_path_src = at(src_file_arr, i);
		const char *base_name = get_filename_without_path(full_path_src);
		String *obj_file = string_concat_cstr(
			conf->arena, 3, "./build_test/.cache/", base_name, ".o");
		String *d_file = string_concat_cstr(
			conf->arena, 3, "./build_test/.cache/", base_name, ".d");

		append(obj_files_vec, string_concat_cstr(conf->arena, 3, "\"",
												 string(obj_file), "\""));
		char *compilation_command = string(string_concat_cstr(
			conf->arena, 8, string(conf->compiler_path),
			" \"-DPROJECT_VERSION=\\\"", string(conf->version),
			"\\\"\" @./build_test/.cache/compile.rsp \"", full_path_src,
			"\" -o \"", string(obj_file), "\""));
		cmd_err = system(compilation_command);
		if (cmd_err) {
			flint_error("Build project", FLINT_ERR_CMD_EXECUTION);
			build_test_status = FLINT_ERR_CMD_EXECUTION;
			goto CLEANUP;
		}
	}
	String *obj_files_list = length(obj_files_vec) > 0
								 ? string_join(conf->arena, obj_files_vec, " ")
								 : string_from(conf->arena, "");
#if defined(_WIN32)
	const char *exe_ext = ".exe";
	const char *objs_arg = "./build_test/.cache/*.o";
#else
	const char *exe_ext = "";
	const char *objs_arg = "./build_test/.cache/*.o";
#endif

	bool has_stat_libs = (stat_lib != NULL && string_len(stat_lib) > 0) ||
						 length(stat_file_arr) > 0;
	const char *link_objs = has_stat_libs ? objs_arg : string(obj_files_list);

	for (int i = 0; i < length(test_file_arr); i++) {
		const char *base_name = get_filename_without_path(at(test_file_arr, i));
		String *obj_file = string_concat_cstr(
			conf->arena, 3, "./build_test/.cache/", base_name, ".o");
		char *compilation_command = string(string_concat_cstr(
			conf->arena, 8, string(conf->compiler_path),
			" \"-DPROJECT_VERSION=\\\"", string(conf->version),
			"\\\"\" @./build_test/.cache/compile.rsp \"", at(test_file_arr, i),
			"\" -o \"", string(obj_file), "\""));

		cmd_err = system(compilation_command);
		if (cmd_err) {
			flint_error("Compile test", FLINT_ERR_CMD_EXECUTION);
			build_test_status = FLINT_ERR_CMD_EXECUTION;
			goto CLEANUP;
		}
		String *target_path =
			string_concat_cstr(conf->arena, 3, "./build_test/",
							   string(conf->project_name), exe_ext);
		// cmd_err = system(string(string_concat_cstr(
		// 	conf->arena, 8, string(conf->compiler_path), " ", link_objs, " ",
		// 	shared_lib_str, " -o \"", string(target_path),
		// 	"\" @./build_test/.cache/lib_links.rsp")));
		// if (cmd_err) {
		// 	flint_error("Build project", FLINT_ERR_CMD_EXECUTION);
		// 	build_test_status = FLINT_ERR_CMD_EXECUTION;
		// 	goto CLEANUP;
		// }

		cmd_err = system(string(string_concat_cstr(
			conf->arena, 10, string(conf->compiler_path), " \"",
			string(obj_file), "\" ", link_objs, " ", shared_lib_str, " -o \"",
			string(target_path), "\" @./build_test/.cache/lib_links.rsp")));
		if (cmd_err) {
			flint_error("Build project", FLINT_ERR_CMD_EXECUTION);
			build_test_status = FLINT_ERR_CMD_EXECUTION;
			goto CLEANUP;
		}
		char command[4096];

#if defined(_WIN32)
		char abs_path[MAX_PATH];
		if (_fullpath(abs_path, string(target_path), sizeof(abs_path)) !=
			NULL) {
			for (int i = 0; abs_path[i] != '\0'; i++) {
				if (abs_path[i] == '/')
					abs_path[i] = '\\';
			}
			snprintf(command, sizeof(command), "\"%s\"", abs_path);
		} else {
			snprintf(command, sizeof(command), "\"%s\"", path_str);
		}
#else
		snprintf(command, sizeof(command), "\"%s\"", string(target_path));
#endif

		int cmd_err = system(command);
		remove(string(obj_file));
	}

CLEANUP:
	if (directory_exists("build_test")) {
		Arena *scratch = arena_init(1024);
		remove_directory(scratch, "build_test");
		arena_free(&scratch);
	}
	return output ? FLINT_OK_VAL(flint_res_string_t, output)
				  : FLINT_ERR_VAL(flint_res_string_t, build_test_status);
}
