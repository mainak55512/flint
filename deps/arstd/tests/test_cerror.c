#include <cassert.h>
#include <cerror.h>
#include <string.h>

CERROR_RESULT(int, IntResult);
CERROR_RESULT(double, DoubleResult);

static IntResult safe_div(int a, int b) {
  if (b == 0) {
    return ERR(IntResult, cerror("ERR_DIV_ZERO"));
  }
  return OK(IntResult, a / b);
}

// Tests 3-argument TRY(out, Type, expr)
static IntResult div_then_add(int a, int b, int addend) {
  int q = 0;
  TRY(q, IntResult, safe_div(a, b));
  return OK(IntResult, q + addend);
}

// Tests 4-argument TRY(out, RetType, ExprType, expr)
static DoubleResult div_to_double(int a, int b) {
  int q = 0;
  TRY(q, DoubleResult, IntResult, safe_div(a, b));
  return OK(DoubleResult, (double)q * 1.5);
}

int main(void) {
  // 1. Built-in errors
  TEST_ASSERT(CERROR_OK.code == 0, "CERROR_OK code", "expected 0");
  TEST_ASSERT(CERROR_DEFAULT.code == -1, "CERROR_DEFAULT code", "expected -1");

  // 2. Register and lookup custom errors
  const cerror_entry_t custom_errors[] = {
      {"ERR_DIV_ZERO", "Division by zero"},
      {"ERR_NOT_FOUND", "Item not found"},
  };
  CERROR_REGISTER(custom_errors);

  cerror_t e_div = cerror("ERR_DIV_ZERO");
  TEST_ASSERT(e_div.code != 0, "cerror lookup", "expected non-zero code");
  TEST_ASSERT(strcmp(cerror_err_name(e_div), "ERR_DIV_ZERO") == 0,
              "cerror_err_name", "expected ERR_DIV_ZERO");
  TEST_ASSERT(strcmp(cerror_strerror(e_div), "Division by zero") == 0,
              "cerror_strerror", "expected \"Division by zero\"");

  // 3. OK / ERR / IS_OK / IS_ERR
  IntResult ok_res = safe_div(20, 4);
  IntResult err_res = safe_div(20, 0);

  TEST_ASSERT(IS_OK(ok_res) && !IS_ERR(ok_res), "IS_OK / IS_ERR on OK",
              "expected OK");
  TEST_ASSERT(IS_ERR(err_res) && !IS_OK(err_res), "IS_OK / IS_ERR on ERR",
              "expected ERR");

  // 4. UNWRAP, EXPECT, UNWRAP_OR
  TEST_ASSERT(UNWRAP(IntResult, ok_res) == 5, "UNWRAP on OK", "expected 5");
  TEST_ASSERT(EXPECT(IntResult, ok_res, "should not fail") == 5, "EXPECT on OK",
              "expected 5");
  TEST_ASSERT(UNWRAP_OR(IntResult, ok_res, -1) == 5, "UNWRAP_OR on OK",
              "expected 5");
  TEST_ASSERT(UNWRAP_OR(IntResult, err_res, -99) == -99, "UNWRAP_OR on ERR",
              "expected fallback -99");

  // 5. TRY (3-arg and 4-arg propagation)
  IntResult r1 = div_then_add(10, 2, 3);
  TEST_ASSERT(IS_OK(r1) && r1.ok == 8, "TRY 3-arg success", "expected 8");

  IntResult r2 = div_then_add(10, 0, 3);
  TEST_ASSERT(IS_ERR(r2) &&
                  strcmp(cerror_err_name(r2.err), "ERR_DIV_ZERO") == 0,
              "TRY 3-arg error propagation", "expected ERR_DIV_ZERO");

  DoubleResult d1 = div_to_double(10, 2);
  TEST_ASSERT(IS_OK(d1) && d1.ok == 7.5, "TRY 4-arg success", "expected 7.5");

  DoubleResult d2 = div_to_double(10, 0);
  TEST_ASSERT(IS_ERR(d2) &&
                  strcmp(cerror_err_name(d2.err), "ERR_DIV_ZERO") == 0,
              "TRY 4-arg error propagation", "expected ERR_DIV_ZERO");

  TEST_EXIT();
}
