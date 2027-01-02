#include <arena.h>
#include <cassert.h>
#include <cmap.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  Arena *arena = arena_init(16384);

  // 1. Init & empty state
  Cmap(int) scores = map_init(arena);
  TEST_ASSERT(scores != NULL, "map_init", "returned NULL");
  TEST_ASSERT(map_len(scores) == 0, "map_len initial", "expected 0");
  TEST_ASSERT(map_has(scores, "alice") == false, "map_has empty",
              "expected false");
  TEST_ASSERT(map_get_ptr(scores, "alice") == NULL, "map_get_ptr missing",
              "expected NULL");

  // 2. Add, get, has, overwrite
  map_add(scores, "alice", 100);
  map_add(scores, "bob", 85);
  map_add(scores, "charlie", 92);

  TEST_ASSERT(map_len(scores) == 3, "map_len after 3 adds", "expected 3");
  TEST_ASSERT(map_has(scores, "bob") == true, "map_has existing",
              "expected true");
  TEST_ASSERT(map_get(scores, "alice") == 100 && map_get(scores, "bob") == 85 &&
                  map_get(scores, "charlie") == 92,
              "map_get values", "value mismatch");

  int *bob_ptr = map_get_ptr(scores, "bob");
  TEST_ASSERT(bob_ptr != NULL && *bob_ptr == 85, "map_get_ptr existing",
              "expected pointer to 85");

  map_add(scores, "bob", 99);
  TEST_ASSERT(map_len(scores) == 3, "map_len after overwrite",
              "length should remain 3");
  TEST_ASSERT(map_get(scores, "bob") == 99, "map_get after overwrite",
              "expected 99");

  // 3. Remove
  TEST_ASSERT(map_remove(scores, "bob") == true, "map_remove existing",
              "expected true");
  TEST_ASSERT(map_remove(scores, "bob") == false, "map_remove already removed",
              "expected false");
  TEST_ASSERT(map_has(scores, "bob") == false && map_len(scores) == 2,
              "state after remove", "expected bob absent and len 2");

  // 4. Keys
  Vector(char *) keys = map_keys(scores);
  TEST_ASSERT(length(keys) == 2, "map_keys length", "expected 2");

  bool found_alice = false;
  bool found_charlie = false;
  for (int i = 0; i < length(keys); i++) {
    if (strcmp(at(keys, i), "alice") == 0)
      found_alice = true;
    if (strcmp(at(keys, i), "charlie") == 0)
      found_charlie = true;
  }
  TEST_ASSERT(found_alice && found_charlie, "map_keys contents",
              "missing expected keys");

  // 5. Stress / resize test
  char key_buf[32];
  for (int i = 0; i < 64; i++) {
    snprintf(key_buf, sizeof(key_buf), "key_%d", i);
    map_add(scores, key_buf, i * 2);
  }
  TEST_ASSERT(map_len(scores) == 66, "map_len after bulk insert",
              "expected 66");
  TEST_ASSERT(map_get(scores, "key_0") == 0 && map_get(scores, "key_63") == 126,
              "map_get after resize", "values corrupted after rehash");

  // 6. Free
  map_free(&scores);
  TEST_ASSERT(scores == NULL, "map_free", "map pointer not set to NULL");

  arena_free(&arena);
  TEST_EXIT();
}
