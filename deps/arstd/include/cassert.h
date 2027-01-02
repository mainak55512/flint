#ifndef C_ASSERT_H
#define C_ASSERT_H

#include <stdio.h>

#define COLOR_GREEN "\033[32m"
#define COLOR_RED "\033[31m"
#define COLOR_RESET "\033[0m"

static int test_failures = 0;

#define TEST_ASSERT(cond, context, reason)                                     \
  do {                                                                         \
    if (cond) {                                                                \
      printf(COLOR_GREEN "[PASS]" COLOR_RESET ": %s\n", (context));            \
    } else {                                                                   \
      printf(COLOR_RED "[FAIL]" COLOR_RESET ": %s (%s)\n", (context),          \
             (reason));                                                        \
      test_failures++;                                                         \
    }                                                                          \
  } while (0)

#define TEST_EXIT() return (test_failures > 0 ? 1 : 0)

#endif
