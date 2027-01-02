#include <arena.h>
#include <cassert.h>
#include <cvector.h>
#include <math.h>

typedef struct {
  int x;
  int y;
} Point;

int main(void) {
  Arena *arena = arena_init(4096);

  // 1. Primitive int vector
  Vector(int) nums = vector_init(arena);
  TEST_ASSERT(nums != NULL, "vector_init int", "returned NULL");
  TEST_ASSERT(length(nums) == 0, "vector initial length", "expected 0");

  for (int i = 0; i < 50; i++) {
    append(nums, i * 10);
  }
  TEST_ASSERT(length(nums) == 50, "vector length after 50 appends",
              "expected 50");
  TEST_ASSERT(at(nums, 0) == 0 && at(nums, 25) == 250 && at(nums, 49) == 490,
              "vector at() values", "element mismatch");

  // 2. Pop elements
  int last = pop(nums);
  TEST_ASSERT(last == 490, "vector pop value", "expected 490");
  TEST_ASSERT(length(nums) == 49, "vector length after pop", "expected 49");

  // 3. Struct vector
  Vector(Point) pts = vector_init(arena);
  TEST_ASSERT(pts != NULL, "vector_init struct", "returned NULL");

  Point p1 = {.x = 1, .y = 2};
  Point p2 = {.x = 3, .y = 4};
  append(pts, p1);
  append(pts, p2);

  TEST_ASSERT(length(pts) == 2, "struct vector length", "expected 2");
  TEST_ASSERT(at(pts, 0).x == 1 && at(pts, 0).y == 2, "struct vector at(0)",
              "point 0 mismatch");
  TEST_ASSERT(at(pts, 1).x == 3 && at(pts, 1).y == 4, "struct vector at(1)",
              "point 1 mismatch");

  Point popped = pop(pts);
  TEST_ASSERT(popped.x == 3 && popped.y == 4, "struct vector pop",
              "popped point mismatch");
  TEST_ASSERT(length(pts) == 1, "struct vector length after pop", "expected 1");

  // 4. Free vectors
  vector_free(&nums);
  vector_free(&pts);
  TEST_ASSERT(nums == NULL && pts == NULL, "vector_free",
              "vector pointers not set to NULL");

  arena_free(&arena);
  TEST_EXIT();
}
