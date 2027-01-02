/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the statuses.
 */

#include <stddef.h>
#include <test.h>
#include "../include/prng_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_test {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum prng_status status.
   */
  enum prng_status status;

  /**
   * Its sentence.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and the numbers right before and behind them, which are none.
 */
static const struct status_test status_tests[] = {
  {"the sentence for PRNG_OK", PRNG_OK, "It worked."},
  {"the sentence for PRNG_BAD_ARGUMENT", PRNG_BAD_ARGUMENT, "The call is wrong: a pointer is NULL, nobody started the generator, an entry has the size 0 or isn't an index into the weights, a weight is negative, or a maximum isn't above its minimum."},
  {"the sentence for PRNG_NOT_FINITE", PRNG_NOT_FINITE, "A weight or a limit is NaN or infinite."},
  {"the sentence for PRNG_TOO_LARGE", PRNG_TOO_LARGE, "An array is larger than any memory, such as one whose count went below 0, the sum of the weights is above DBL_MAX / 2, or the distance of two limits is infinite."},
  {"the sentence for PRNG_TOO_FEW_ENTRIES", PRNG_TOO_FEW_ENTRIES, "The sample is larger than the pool, or than the number of entries with a weight above 0."},
  {"the sentence for PRNG_CALLBACK_FAILED", PRNG_CALLBACK_FAILED, "The generator of the program gave a number that isn't 0 or more and less than 1."},
  {"the sentence for the number behind them", (enum prng_status)(PRNG_CALLBACK_FAILED + 1), "This number is no status of libprng."},
  {"the sentence for the number before them", (enum prng_status)-1, "This number is no status of libprng."},
};

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(status_tests) / sizeof(status_tests[0]); i++) {
    const char *text = prng_status_text(status_tests[i].status);
    failure_count += unit_test_text(status_tests[i].name, text, status_tests[i].expected);
  }
  return failure_count;
}
