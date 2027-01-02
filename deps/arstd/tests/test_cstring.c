#include <arena.h>
#include <cassert.h>
#include <cstring.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  Arena *arena = arena_init(16384);

  // 1. Creation & basic accessors
  String *s = string_from(arena, "Hello, World!");
  TEST_ASSERT(s != NULL, "string_from", "returned NULL");
  TEST_ASSERT(string_len(s) == 13, "string_len", "expected 13");
  TEST_ASSERT(strcmp(string(s), "Hello, World!") == 0, "string() cstr",
              "content mismatch");

  String *s_len = string_from_len(arena, 5, "Hello, World!");
  TEST_ASSERT(strcmp(string(s_len), "Hello") == 0 && string_len(s_len) == 5,
              "string_from_len", "expected \"Hello\" with len 5");

  String *fmt = string_format(arena, "%s=%d", "answer", 42);
  TEST_ASSERT(strcmp(string(fmt), "answer=42") == 0, "string_format",
              "expected \"answer=42\"");

  String *cloned = string_clone(arena, s);
  TEST_ASSERT(cloned != s && strcmp(string(cloned), string(s)) == 0,
              "string_clone", "clone failed or aliased original");

  // 2. Concatenation
  String *a = string_from(arena, "foo");
  String *b = string_from(arena, "bar");
  String *c = string_from(arena, "baz");
  String *cat = string_concat(arena, 3, a, b, c);
  TEST_ASSERT(strcmp(string(cat), "foobarbaz") == 0, "string_concat",
              "expected \"foobarbaz\"");

  String *cat_cstr = string_concat_cstr(arena, 3, "one-", "two-", "three");
  TEST_ASSERT(strcmp(string(cat_cstr), "one-two-three") == 0,
              "string_concat_cstr", "expected \"one-two-three\"");

  // 3. Substring & transformations
  String *sub = string_sub(arena, s, 7, 12);
  TEST_ASSERT(strcmp(string(sub), "World") == 0, "string_sub",
              "expected \"World\"");

  String *padded = string_from(arena, "  \t hello \n ");
  String *trimmed = string_trim(arena, padded);
  TEST_ASSERT(strcmp(string(trimmed), "hello") == 0, "string_trim",
              "expected \"hello\"");

  TEST_ASSERT(strcmp(string(string_upper(arena, trimmed)), "HELLO") == 0,
              "string_upper", "expected \"HELLO\"");
  TEST_ASSERT(strcmp(string(string_lower(arena, s)), "hello, world!") == 0,
              "string_lower", "expected \"hello, world!\"");
  TEST_ASSERT(strcmp(string(string_reverse(arena, a)), "oof") == 0,
              "string_reverse", "expected \"oof\"");
  TEST_ASSERT(strcmp(string(string_repeat(arena, a, 3)), "foofoofoo") == 0,
              "string_repeat", "expected \"foofoofoo\"");

  // 4. Comparisons & searching
  String *s_lower = string_from(arena, "hello, world!");
  TEST_ASSERT(string_comp(s, s_lower) == true, "string_comp (case-insensitive)",
              "expected true");
  TEST_ASSERT(string_comp_case(s, s_lower) == false,
              "string_comp_case mismatch", "expected false");
  TEST_ASSERT(string_comp_case(s, cloned) == true, "string_comp_case match",
              "expected true");

  TEST_ASSERT(string_starts_with(s, "Hello") == true, "string_starts_with",
              "expected true");
  TEST_ASSERT(string_ends_with(s, "World!") == true, "string_ends_with",
              "expected true");
  TEST_ASSERT(string_find(s, "World") == 7, "string_find found", "expected 7");
  TEST_ASSERT(string_find(s, "Missing") == -1, "string_find missing",
              "expected -1");
  TEST_ASSERT(string_contains(s, "lo, Wo") == true, "string_contains",
              "expected true");

  // 5. Replace, split, join
  String *rep = string_replace(arena, string_from(arena, "a-b-a"), "a", "X");
  TEST_ASSERT(strcmp(string(rep), "X-b-X") == 0, "string_replace",
              "expected \"X-b-X\"");

  String *csv = string_from(arena, "red,green,blue");
  Vector(String *) parts = string_split(arena, csv, ",");
  TEST_ASSERT(length(parts) == 3, "string_split length", "expected 3 parts");
  TEST_ASSERT(strcmp(string(at(parts, 0)), "red") == 0 &&
                  strcmp(string(at(parts, 1)), "green") == 0 &&
                  strcmp(string(at(parts, 2)), "blue") == 0,
              "string_split items", "split items mismatch");

  String *joined = string_join(arena, parts, " | ");
  TEST_ASSERT(strcmp(string(joined), "red | green | blue") == 0, "string_join",
              "expected \"red | green | blue\"");

  // 6. File I/O
  const char *tmp_path = "test_cstring_tmp.txt";
  TEST_ASSERT(string_write_file(s, tmp_path) == true, "string_write_file",
              "write failed");
  String *read_back = string_read_file(arena, tmp_path);
  TEST_ASSERT(read_back != NULL && strcmp(string(read_back), string(s)) == 0,
              "string_read_file", "read content mismatch");
  remove(tmp_path);

  // 7. StringView section
  StringView sv = sv_from("  alpha:beta:gamma  ");
  TEST_ASSERT(sv.length == 20, "sv_from length", "expected 20");

  StringView sv_t = sv_trim(sv);
  TEST_ASSERT(sv_eq_cstr(sv_t, "alpha:beta:gamma"), "sv_trim & sv_eq_cstr",
              "expected trimmed view");
  TEST_ASSERT(sv_starts_with(sv_t, "alpha"), "sv_starts_with", "expected true");
  TEST_ASSERT(sv_ends_with(sv_t, "gamma"), "sv_ends_with", "expected true");

  StringView sv_part = sv_sub(sv_t, 0, 5);
  TEST_ASSERT(sv_eq(sv_part, sv_from_len("alphaXYZ", 5)),
              "sv_sub & sv_from_len & sv_eq", "expected \"alpha\"");

  StringView sv_from_s = sv_from_string(a);
  String *back_to_s = sv_to_string(arena, sv_from_s);
  TEST_ASSERT(strcmp(string(back_to_s), "foo") == 0,
              "sv_from_string & sv_to_string", "expected \"foo\"");

  StringView tok1 = sv_chop_by_delim(&sv_t, ':');
  StringView tok2 = sv_chop_by_delim(&sv_t, ':');
  TEST_ASSERT(sv_eq_cstr(tok1, "alpha") && sv_eq_cstr(tok2, "beta") &&
                  sv_eq_cstr(sv_t, "gamma"),
              "sv_chop_by_delim", "chopped tokens mismatch");

  arena_free(&arena);
  TEST_EXIT();
}
