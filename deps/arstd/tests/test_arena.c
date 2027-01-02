#include <arena.h>
#include <cassert.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  int id;
  double value;
} TestItem;

int main(void) {
  // 1. Aligned memory helpers
  void *raw = m_align_alloc(128);
  TEST_ASSERT(raw != NULL, "m_align_alloc", "returned NULL");

  memset(raw, 0xAB, 128);
  void *resized = m_align_realloc(raw, 128, 256);
  TEST_ASSERT(resized != NULL, "m_align_realloc", "returned NULL");
  TEST_ASSERT(((unsigned char *)resized)[0] == 0xAB &&
                  ((unsigned char *)resized)[127] == 0xAB,
              "m_align_realloc preserves data", "data corrupted after realloc");
  m_align_free(resized);

  // 2. Arena init, capacity, and used
  Arena *arena = arena_init(1024);
  TEST_ASSERT(arena != NULL, "arena_init", "returned NULL");
  TEST_ASSERT(arena_capacity(arena) >= 1024, "arena_capacity",
              "capacity smaller than requested");
  TEST_ASSERT(arena_used(arena) == 0, "arena_used initial",
              "initial used bytes should be 0");

  // 3. arena_alloc and arena_push
  char *buf = (char *)arena_alloc(arena, 64);
  TEST_ASSERT(buf != NULL, "arena_alloc", "returned NULL");
  TEST_ASSERT(arena_used(arena) >= 64, "arena_used after alloc",
              "used bytes did not increase");

  TestItem *items = arena_push(arena, TestItem, 4);
  TEST_ASSERT(items != NULL, "arena_push", "returned NULL");
  items[0] = (TestItem){.id = 1, .value = 3.14};
  items[3] = (TestItem){.id = 4, .value = 6.28};
  TEST_ASSERT(items[0].id == 1 && items[3].id == 4, "arena_push read/write",
              "stored struct values mismatch");

  // 4. Temporary checkpoint (arena_temp_begin / arena_temp_end)
  size_t used_before_temp = arena_used(arena);
  ArenaTemp tmp = arena_temp_begin(arena);
  void *scratch = arena_alloc(arena, 256);
  TEST_ASSERT(scratch != NULL, "arena_alloc inside temp", "returned NULL");
  TEST_ASSERT(arena_used(arena) >= used_before_temp + 256,
              "arena_used inside temp", "used bytes did not grow");

  arena_temp_end(tmp);
  TEST_ASSERT(arena_used(arena) == used_before_temp, "arena_temp_end",
              "used bytes not restored to checkpoint");

  // 5. arena_rewind and arena_reset
  arena_rewind(arena);
  TEST_ASSERT(arena_used(arena) == 0, "arena_rewind",
              "used bytes should be 0 after rewind");

  (void)arena_alloc(arena, 128);
  arena_reset(&arena);
  TEST_ASSERT(arena != NULL && arena_used(arena) == 0, "arena_reset",
              "arena should remain valid with 0 used bytes");

  // 6. arena_free and arena_free_secure
  arena_free(&arena);
  TEST_ASSERT(arena == NULL, "arena_free", "arena pointer not set to NULL");

  Arena *sec = arena_init(256);
  char *secret = (char *)arena_alloc(sec, 32);
  strcpy(secret, "sensitive_data");
  arena_free_secure(&sec);
  TEST_ASSERT(sec == NULL, "arena_free_secure",
              "secure arena pointer not set to NULL");

  TEST_EXIT();
}
