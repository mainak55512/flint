#include <flint.h>

flint_res_config_t config_init() {
	Arena *arena = arena_init(1024 * 1024);
	Config *conf = arena_alloc(arena, sizeof(Config));
	if (conf == NULL) {
		return FLINT_ERR_VAL(flint_res_config_t, FLINT_ERR_CONFIG_INIT);
	}
	conf->project_name = NULL;
	conf->project_language = NULL;
	conf->compiler_path = NULL;
	conf->version = NULL;
	conf->executable = true;
	conf->flags = NULL;
	conf->lib_links = NULL;
	conf->excludes = NULL;
	conf->exclude_dirs = NULL;
	conf->exclude_exception = NULL;
	conf->tmpl = NULL;
	conf->sync = NULL;
	conf->dependencies = NULL;
	conf->arena = arena;

	return FLINT_OK_VAL(flint_res_config_t, conf);
}

Sync_config *read_sync_config(Arena *arena, yyjson_val *val) {
	Sync_config *sync_config = arena_alloc(arena, sizeof(Sync_config));
	sync_config->version = safe_get_string(arena, val, "version");
	sync_config->remote = safe_get_string(arena, val, "remote");
	sync_config->hash = safe_get_string(arena, val, "hash");

	size_t idx_sync, max_sync;
	yyjson_val *key_sync, *val_sync;

	sync_config->flags = parse_string_array(arena, val, "flags");
	sync_config->lib_links = parse_string_array(arena, val, "lib_links");
	sync_config->excludes = parse_string_array(arena, val, "excludes");
	sync_config->exclude_dirs = parse_string_array(arena, val, "exclude_dirs");
	sync_config->exclude_exception =
		parse_string_array(arena, val, "exclude_exception");
	yyjson_val *tmpl = yyjson_obj_get(val, "tmpl");
	if (tmpl) {
		sync_config->tmpl = map_init(arena);
		yyjson_obj_foreach(tmpl, idx_sync, max_sync, key_sync, val_sync) {
			map_add(sync_config->tmpl, yyjson_get_str(key_sync),
					string_from(arena, yyjson_get_str(val_sync)));
		}
	}
	return sync_config;
}

void config_free(Config *conf) {
	Arena *arena_to_free = conf->arena;
	arena_free(&arena_to_free);
}

flint_err_t read_flint_composition(char *composition_path, Config *conf) {
	yyjson_doc *doc = yyjson_read_file(composition_path, 0, NULL, NULL);
	if (!doc) {
		// flint_error("Composition file read", FLINT_ERR_COMPOSITION_READ);
		return FLINT_ERR_COMPOSITION_READ;
	}

	yyjson_val *root = yyjson_doc_get_root(doc);
	if (!root) {
		// flint_error("Composition file read", FLINT_ERR_COMPOSITION_READ);
		return FLINT_ERR_COMPOSITION_READ;
	}
	conf->project_name = safe_get_string(conf->arena, root, "project_name");
	conf->project_language =
		safe_get_string(conf->arena, root, "project_language");
	conf->compiler_path = safe_get_string(conf->arena, root, "compiler_path");
	conf->version = safe_get_string(conf->arena, root, "version");
	conf->executable = yyjson_get_bool(yyjson_obj_get(root, "executable"));
	conf->entry_point = safe_get_string(conf->arena, root, "entry_point");

	conf->flags = parse_string_array(conf->arena, root, "flags");
	conf->lib_links = parse_string_array(conf->arena, root, "lib_links");
	conf->excludes = parse_string_array(conf->arena, root, "excludes");
	conf->exclude_dirs = parse_string_array(conf->arena, root, "exclude_dirs");
	conf->exclude_exception =
		parse_string_array(conf->arena, root, "exclude_exception");

	size_t idx, max;
	yyjson_val *val, *key;

	yyjson_val *dependencies = yyjson_obj_get(root, "dependencies");
	conf->dependencies = map_init(conf->arena);

	if (yyjson_is_obj(dependencies)) {
		yyjson_obj_foreach(dependencies, idx, max, key, val) {
			Dependency *dep = arena_alloc(conf->arena, sizeof(Dependency));
			dep->version = safe_get_string(conf->arena, val, "version");
			dep->remote = safe_get_string(conf->arena, val, "remote");
			dep->hash = safe_get_string(conf->arena, val, "hash");
			map_add(conf->dependencies, yyjson_get_str(key), dep);
		}
	}

	yyjson_val *tmpl = yyjson_obj_get(root, "tmpl");
	conf->tmpl = map_init(conf->arena);
	if (yyjson_is_obj(tmpl)) {
		yyjson_obj_foreach(tmpl, idx, max, key, val) {
			map_add(conf->tmpl, yyjson_get_str(key),
					string_from(conf->arena, yyjson_get_str(val)));
		}
	}

	yyjson_val *sync = yyjson_obj_get(root, "sync");
	conf->sync = map_init(conf->arena);
	if (yyjson_is_obj(sync)) {
		yyjson_obj_foreach(sync, idx, max, key, val) {
			Sync_config *sync_config = read_sync_config(conf->arena, val);
			map_add(conf->sync, yyjson_get_str(key), sync_config);
		}
	}

	yyjson_doc_free(doc);
	return FLINT_OK;
}

flint_err_t write_flint_composition(char *composition_path, Config *conf) {
	flint_err_t comp_write_err = FLINT_OK;
	if (!conf || !composition_path)
		return FLINT_ERR_CONFIG_NOT_FOUND;

	yyjson_mut_doc *doc = yyjson_mut_doc_new(NULL);
	yyjson_mut_val *root = yyjson_mut_obj(doc);

	if (!root) {
		comp_write_err = FLINT_ERR_CONFIG_UNKNOWN;
		goto CLEANUP;
	}
	yyjson_mut_doc_set_root(doc, root);

	yyjson_mut_obj_add_str(doc, root, "project_name",
						   safe_str(conf->project_name));
	yyjson_mut_obj_add_str(doc, root, "project_language",
						   safe_str(conf->project_language));
	yyjson_mut_obj_add_str(doc, root, "compiler_path",
						   safe_str(conf->compiler_path));
	yyjson_mut_obj_add_str(doc, root, "version", safe_str(conf->version));
	yyjson_mut_obj_add_bool(doc, root, "executable", conf->executable);
	if (conf->entry_point) {
		yyjson_mut_obj_add_str(doc, root, "entry_point",
							   safe_str(conf->entry_point));
	}

	yyjson_mut_val *flags = yyjson_mut_arr(doc);
	if (conf->flags) {
		for (int i = 0; i < length(conf->flags); i++) {
			String *s = at(conf->flags, i);
			if (s) {
				yyjson_mut_arr_add_str(doc, flags, safe_str(s));
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "flags", flags);

	yyjson_mut_val *lib_links = yyjson_mut_arr(doc);
	if (conf->lib_links) {
		for (int i = 0; i < length(conf->lib_links); i++) {
			String *s = at(conf->lib_links, i);
			if (s) {
				yyjson_mut_arr_add_str(doc, lib_links, safe_str(s));
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "lib_links", lib_links);

	yyjson_mut_val *excludes = yyjson_mut_arr(doc);
	if (conf->excludes) {
		for (int i = 0; i < length(conf->excludes); i++) {
			String *s = at(conf->excludes, i);
			if (s) {
				yyjson_mut_arr_add_str(doc, excludes, safe_str(s));
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "excludes", excludes);

	yyjson_mut_val *exclude_dirs = yyjson_mut_arr(doc);
	if (conf->exclude_dirs) {
		for (int i = 0; i < length(conf->exclude_dirs); i++) {
			String *s = at(conf->exclude_dirs, i);
			if (s) {
				yyjson_mut_arr_add_str(doc, exclude_dirs, safe_str(s));
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "exclude_dirs", exclude_dirs);

	yyjson_mut_val *exclude_exception = yyjson_mut_arr(doc);
	if (conf->exclude_exception) {
		for (int i = 0; i < length(conf->exclude_exception); i++) {
			String *s = at(conf->exclude_exception, i);
			if (s) {
				yyjson_mut_arr_add_str(doc, exclude_exception, safe_str(s));
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "exclude_exception", exclude_exception);

	yyjson_mut_val *tmpl = yyjson_mut_obj(doc);
	if (conf->tmpl) {
		Vector(char *) tmpl_keys = map_keys(conf->tmpl);
		if (tmpl_keys) {
			for (int i = 0; i < length(tmpl_keys); i++) {
				char *k = at(tmpl_keys, i);
				if (!k)
					continue;
				String *v = map_get(conf->tmpl, k);
				yyjson_mut_obj_add_strcpy(doc, tmpl, k, safe_str(v));
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "tmpl", tmpl);

	yyjson_mut_val *dependencies = yyjson_mut_obj(doc);
	if (conf->dependencies) {
		Vector(char *) dependency_keys = map_keys(conf->dependencies);
		if (dependency_keys) {
			for (int i = 0; i < length(dependency_keys); i++) {
				char *key = at(dependency_keys, i);
				if (!key)
					continue;

				Dependency *elem = map_get(conf->dependencies, key);
				if (!elem)
					continue;

				yyjson_mut_val *dep_obj = yyjson_mut_obj(doc);
				yyjson_mut_obj_add_strcpy(doc, dep_obj, "version",
										  safe_str(elem->version));
				yyjson_mut_obj_add_strcpy(doc, dep_obj, "remote",
										  safe_str(elem->remote));
				yyjson_mut_obj_add_strcpy(doc, dep_obj, "hash",
										  safe_str(elem->hash));

				yyjson_mut_obj_add_val(doc, dependencies, key, dep_obj);
			}
		}
	}
	yyjson_mut_obj_add_val(doc, root, "dependencies", dependencies);

	yyjson_mut_val *sync = yyjson_mut_obj(doc);
	yyjson_mut_obj_add_val(doc, root, "sync", sync);

	yyjson_write_flag flg = YYJSON_WRITE_PRETTY;
	yyjson_write_err err;
	bool success =
		yyjson_mut_write_file(composition_path, doc, flg, NULL, &err);

	if (success) {
		// flint_success("Composition created/updated...");
		comp_write_err = FLINT_OK;
	} else {
		// printf("[x] Failed to write JSON: %s (code: %u)\n", err.msg,
		// err.code);
		// flint_error("Write composition", FLINT_ERR_COMPOSITION_WRITE);
		comp_write_err = FLINT_ERR_COMPOSITION_WRITE;
	}

CLEANUP:
	yyjson_mut_doc_free(doc);
	return comp_write_err;
}

flint_res_dep_map_t read_lock_file(Arena *arena) {
	flint_err_t err = FLINT_OK;
	Cmap(Dependency *) lock = map_init(arena);
	if (!file_exists("flint.lock")) {
		return FLINT_OK_VAL(flint_res_dep_map_t, lock);
	}
	yyjson_doc *doc = yyjson_read_file("flint.lock", 0, NULL, NULL);
	if (!doc) {
		return FLINT_ERR_VAL(flint_res_dep_map_t, FLINT_ERR_LOCK);
	}

	yyjson_val *root = yyjson_doc_get_root(doc);
	if (!root) {
		err = FLINT_ERR_LOCK;
		goto CLEANUP;
	}
	yyjson_val *key, *val;
	size_t idx, max;

	if (yyjson_is_obj(root)) {
		yyjson_obj_foreach(root, idx, max, key, val) {
			Dependency *dep = arena_alloc(arena, sizeof(Dependency));
			if (!dep) {
				err = FLINT_ERR_UNKNOWN;
				goto CLEANUP;
			}
			dep->version = safe_get_string(arena, val, "version");
			dep->remote = safe_get_string(arena, val, "remote");
			dep->hash = safe_get_string(arena, val, "hash");
			map_add(lock, yyjson_get_str(key), dep);
		}
	}

CLEANUP:
	yyjson_doc_free(doc);
	return err == FLINT_OK ? FLINT_OK_VAL(flint_res_dep_map_t, lock)
						   : FLINT_ERR_VAL(flint_res_dep_map_t, err);
}

bool lock_contains(Arena *arena, Cmap(Dependency *) lock, char *libURL) {
	if (!libURL) {
		return true;
	}
	if (map_len(lock)) {
		char *repo_name = get_repo_name(arena, libURL);
		if (map_has(lock, repo_name)) {
			Dependency *lock_entry = map_get(lock, repo_name);
			if (lock_entry) {
				if (!directory_exists(string(
						string_concat_cstr(arena, 2, "deps/", repo_name))) ||
					STR_CMP(string(lock_entry->remote), libURL) != 0) {
					return false;
				}
				return true;
			}
		}
	}
	return false;
}

flint_err_t write_lock_file(Cmap(Dependency *) lock) {
	flint_err_t lock_write_err = FLINT_OK;
	yyjson_mut_doc *doc = yyjson_mut_doc_new(NULL);
	yyjson_mut_val *root = yyjson_mut_obj(doc);
	if (!root) {
		lock_write_err = FLINT_ERR_LOCK;
		goto CLEANUP;
	}
	yyjson_mut_doc_set_root(doc, root);
	if (lock) {
		Vector(char *) dependency_keys = map_keys(lock);
		if (dependency_keys) {
			for (int i = 0; i < length(dependency_keys); i++) {
				char *key = at(dependency_keys, i);
				if (!key)
					continue;

				Dependency *elem = map_get(lock, key);
				if (!elem)
					continue;

				yyjson_mut_val *dep_obj = yyjson_mut_obj(doc);
				yyjson_mut_obj_add_strcpy(doc, dep_obj, "version",
										  safe_str(elem->version));
				yyjson_mut_obj_add_strcpy(doc, dep_obj, "remote",
										  safe_str(elem->remote));
				yyjson_mut_obj_add_strcpy(doc, dep_obj, "hash",
										  safe_str(elem->hash));

				yyjson_mut_obj_add_val(doc, root, key, dep_obj);
			}
		}
	}
	yyjson_write_flag flg = YYJSON_WRITE_PRETTY;
	yyjson_write_err err;
	if (!yyjson_mut_write_file("flint.lock", doc, flg, NULL, &err)) {
		lock_write_err = FLINT_ERR_LOCK;
	}

CLEANUP:
	yyjson_mut_doc_free(doc);
	return lock_write_err;
}

flint_err_t generate_compile_commands(Config *conf) {
	flint_err_t err = FLINT_OK;
	char *output_file = "compile_commands.json";
	// int success = 1;
	String *cwd = get_current_working_dir(conf->arena);

	Vector(const char *) include_paths = vector_init(conf->arena);
	Vector(const char *) src_paths = vector_init(conf->arena);
	Vector(const char *) static_libs = vector_init(conf->arena);
	Vector(const char *) shared_libs = vector_init(conf->arena);
	size_t idx = 0, max = 0;
	yyjson_val *val, *key;
	err = traverse_dir(conf->arena, string_from(conf->arena, "."), src_paths,
					   include_paths, static_libs, shared_libs,
					   conf->exclude_dirs);

	if (err != FLINT_OK) {
		return err;
	}
	if (conf->exclude_exception) {
		for (int i = 0; i < length(conf->exclude_exception); i++) {
			set_add(src_paths, string(at(conf->exclude_exception, i)));
			set_add(include_paths, string(at(conf->exclude_exception, i)));
		}
	}
	Vector(char *) source_files = vector_init(conf->arena);
	get_src_vec(conf, src_paths, source_files, cwd);

	yyjson_mut_doc *out_doc = yyjson_mut_doc_new(NULL);
	yyjson_mut_val *out_root = yyjson_mut_arr(out_doc);
	yyjson_mut_doc_set_root(out_doc, out_root);

	String *includes = string_from(conf->arena, "");
	for (size_t i = 0; i < length(include_paths); i++) {
		includes = string_concat_cstr(conf->arena, 3, string(includes), " -I",
									  at(include_paths, i));
	}

	for (size_t i = 0; i < length(source_files); i++) {
		yyjson_mut_val *entry = yyjson_mut_arr_add_obj(out_doc, out_root);

		if (!yyjson_mut_obj_add_str(out_doc, entry, "directory", string(cwd))) {
			err = FLINT_ERR_COMPILE_COMMANDS;
			goto CLEANUP;
		}
		if (!yyjson_mut_obj_add_str(out_doc, entry, "file",
									at(source_files, i))) {
			err = FLINT_ERR_COMPILE_COMMANDS;
			goto CLEANUP;
		}

		String *command = string_from(conf->arena, "");
		command =
			string_concat_cstr(conf->arena, 7, string(conf->compiler_path),
							   " -c ", at(source_files, i), string(includes),
							   " -o ", at(source_files, i), ".o");

		if (!yyjson_mut_obj_add_str(out_doc, entry, "command",
									string(command))) {
			err = FLINT_ERR_COMPILE_COMMANDS;
			goto CLEANUP;
		}
	}

	yyjson_write_err write_err;
	yyjson_write_flag flg = YYJSON_WRITE_PRETTY | YYJSON_WRITE_ESCAPE_UNICODE;

	if (!yyjson_mut_write_file(output_file, out_doc, flg, NULL, &write_err)) {
		err = FLINT_ERR_COMPILE_COMMANDS;
		goto CLEANUP;
	}

CLEANUP:
	yyjson_mut_doc_free(out_doc);
	return err;
}

bool is_mybuild_config_present(char *filename) {
	FILE *file = fopen(filename, "r");
	if (file) {
		fclose(file);
		return true;
	}
	return false;
}

void _add_local(Config *conf, int lib_count, char **lib_link, char *element) {
	char *prefix = "-";
	Vector(String *) element_arr = conf->flags;
	if (STR_CMP(element, "lib_links") == 0) {
		prefix = "-l";
		element_arr = conf->lib_links;
	}

	for (int i = 0; i < lib_count; i++) {
		char *current_lib = lib_link[i];
		set_add_str(element_arr,
					string_concat_cstr(conf->arena, 2, prefix, current_lib));
	}
}

flint_err_t add_local_lib(int lib_count, char **lib_link) {
	// Config *conf = config_init();
	// read_flint_composition("composition.json", conf);
	flint_err_t err = FLINT_OK;
	flint_res_config_t conf_wraper = config_init();
	if (conf_wraper.err != FLINT_OK) {
		flint_error("Sync library", conf_wraper.err);
		return conf_wraper.err;
	}
	Config *conf = conf_wraper.value;
	err = read_flint_composition("composition.json", conf);

	if (err != FLINT_OK) {
		flint_error("Add library", err);
		goto CLEANUP;
	}
	_add_local(conf, lib_count, lib_link, "lib_links");
	write_flint_composition("composition.json", conf);
CLEANUP:
	config_free(conf);
	return err;
}
flint_err_t add_flag(int lib_count, char **lib_link) {
	// Config *conf = config_init();
	// read_flint_composition("composition.json", conf);
	flint_err_t err = FLINT_OK;
	flint_res_config_t conf_wraper = config_init();
	if (conf_wraper.err != FLINT_OK) {
		flint_error("Sync library", conf_wraper.err);
		return conf_wraper.err;
	}
	Config *conf = conf_wraper.value;
	err = read_flint_composition("composition.json", conf);

	if (err != FLINT_OK) {
		flint_error("Add library", err);
		goto CLEANUP;
	}
	_add_local(conf, lib_count, lib_link, "flags");
	write_flint_composition("composition.json", conf);
CLEANUP:
	config_free(conf);
	return err;
}
