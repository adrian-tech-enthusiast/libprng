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
 * @file fill_unit_tests.c
 * @brief The unit tests of prng_fill_between().
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <test.h>
#include "../include/prng.h"
#include "fill_unit_tests.h"

/**
 * The number of values in the arrays here.
 */
#define VALUE_COUNT 4

/**
 * What stands in an array before a call.
 */
#define UNTOUCHED_VALUE 777.0

/**
 * The number of values that a real generator draws.
 */
#define DRAWN_COUNT 1000

/**
 * A generator that gives the numbers of a list, one after the other.
 */
struct number_list {

  /**
   * The numbers.
   *
   * @var const double *numbers.
   */
  const double *numbers;

  /**
   * How many were taken.
   *
   * @var size_t taken_count.
   */
  size_t taken_count;
};

/**
 * Give the next number of a list.
 *
 * @param void *context
 *   The struct number_list.
 *
 * @return double
 *   The number.
 */
static double next_number(void *context) {
  struct number_list *list = context;
  double number = list->numbers[list->taken_count];
  list->taken_count++;
  return number;
}

/**
 * Give one half, without any context.
 *
 * @param void *context
 *   NULL.
 *
 * @return double
 *   0.5, or NaN with a context.
 */
static double give_half(void *context) {
  return (context == NULL) ? 0.5 : (double)NAN;
}

/**
 * Numbers from the smallest one to the largest one.
 */
static const double good_numbers[VALUE_COUNT] = {0.0, 0.25, 0.5, 1.0 - 0x1p-53};

/**
 * Two limits, and what the good numbers become between them.
 */
struct known_fill {

  /**
   * What the case is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The lower limit.
   *
   * @var double minimum.
   */
  double minimum;

  /**
   * The upper limit.
   *
   * @var double maximum.
   */
  double maximum;

  /**
   * The values.
   *
   * @var double expected[VALUE_COUNT].
   */
  double expected[VALUE_COUNT];
};

/**
 * The known values. Between 1 and 2, the last sum is rounded up to 2, so the double below it has to
 * stand there. The last two limits are neighbors, so only one of them can come up.
 */
static const struct known_fill known_fills[] = {
  {"between 0 and 1, they are the numbers themselves", 0.0, 1.0, {0.0, 0.25, 0.5, 1.0 - 0x1p-53}},
  {"between -2 and 6", -2.0, 6.0, {-2.0, 0.0, 2.0, 6.0 - 0x1p-50}},
  {"between 1 and 2, a sum that is rounded up to the limit", 1.0, 2.0, {1.0, 1.25, 1.5, 2.0 - 0x1p-52}},
  {"between -2 and -1, the same below 0", -2.0, -1.0, {-2.0, -1.75, -1.5, -1.0 - 0x1p-52}},
  {"between -0.1 and 0.2, where each step is rounded", -0.1, 0.2, {-0.1, -0.024999999999999994, 0.05000000000000002, 0.19999999999999998}},
  {"between the smallest doubles", 0.0, DBL_TRUE_MIN, {0.0, 0.0, 0.0, 0.0}},
};

/**
 * Two limits that are refused.
 */
struct refused_limits {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The lower limit.
   *
   * @var double minimum.
   */
  double minimum;

  /**
   * The upper limit.
   *
   * @var double maximum.
   */
  double maximum;

  /**
   * What the call has to say.
   *
   * @var enum prng_status expected.
   */
  enum prng_status expected;
};

/**
 * The refused limits.
 */
static const struct refused_limits refused_limits[] = {
  {"a maximum that is the minimum", 1.0, 1.0, PRNG_BAD_ARGUMENT},
  {"a maximum below the minimum", 1.0, -1.0, PRNG_BAD_ARGUMENT},
  {"a minimum that is NaN", NAN, 1.0, PRNG_NOT_FINITE},
  {"a maximum that is NaN", 0.0, NAN, PRNG_NOT_FINITE},
  {"an infinite minimum", -INFINITY, 1.0, PRNG_NOT_FINITE},
  {"an infinite maximum", 0.0, INFINITY, PRNG_NOT_FINITE},
  {"limits with an infinite distance", -DBL_MAX, DBL_MAX, PRNG_TOO_LARGE},
};

/**
 * A number that no generator may give.
 */
struct wrong_number {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number.
   *
   * @var double number.
   */
  double number;
};

/**
 * The wrong numbers.
 */
static const struct wrong_number wrong_numbers[] = {
  {"a generator that gives 1", 1.0},
  {"a generator that gives a negative number", -0x1p-60},
  {"a generator that gives NaN", NAN},
  {"a generator that gives an infinite number", INFINITY},
};

/**
 * Fill an array with what no call writes.
 *
 * @param double *values_out
 *   Receives VALUE_COUNT values.
 */
static void clear_values(double *values_out) {
  for (size_t i = 0; i < VALUE_COUNT; i++) {
    values_out[i] = UNTOUCHED_VALUE;
  }
}

/**
 * Count the values from a place on that a call has written.
 *
 * @param const double *values
 *   The array, with VALUE_COUNT values.
 * @param size_t first
 *   The place.
 *
 * @return size_t
 *   How many aren't as they were.
 */
static size_t count_written(const double *values, size_t first) {
  size_t written_count = 0;
  for (size_t i = first; i < VALUE_COUNT; i++) {
    written_count += (values[i] == UNTOUCHED_VALUE) ? 0 : 1;
  }
  return written_count;
}

/**
 * Check the values between two known limits.
 *
 * @param const struct known_fill *known
 *   The limits and the values.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_known_fill(const struct known_fill *known) {
  struct number_list list = {.numbers = good_numbers, .taken_count = 0};
  double values[VALUE_COUNT];
  clear_values(values);
  enum prng_status status = prng_fill_between(next_number, &list, known->minimum, known->maximum, values, VALUE_COUNT);
  int wrong_count = 0;
  for (size_t i = 0; i < VALUE_COUNT; i++) {
    wrong_count += (values[i] == known->expected[i]) ? 0 : 1;
  }
  return unit_test_report("prng_fill_between()", status == PRNG_OK && wrong_count == 0 && list.taken_count == VALUE_COUNT, known->name);
}

/**
 * Check that limits are refused before a number is taken, for some values and for none.
 *
 * @param const struct refused_limits *refused
 *   The limits.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_refused_limits(const struct refused_limits *refused) {
  struct number_list list = {.numbers = good_numbers, .taken_count = 0};
  double values[VALUE_COUNT];
  clear_values(values);
  enum prng_status status = prng_fill_between(next_number, &list, refused->minimum, refused->maximum, values, VALUE_COUNT);
  enum prng_status empty_status = prng_fill_between(next_number, &list, refused->minimum, refused->maximum, values, 0);
  size_t written_count = count_written(values, 0);
  bool is_refused = (status == refused->expected && empty_status == refused->expected);
  return unit_test_report("prng_fill_between()", is_refused && written_count == 0 && list.taken_count == 0, refused->name);
}

/**
 * Check that a wrong number ends the call: the values before it are new, and the others stay.
 *
 * @param const struct wrong_number *wrong
 *   The number, which is the third one.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_wrong_number(const struct wrong_number *wrong) {
  const double numbers[VALUE_COUNT] = {0.5, 0.25, wrong->number, 0.5};
  struct number_list list = {.numbers = numbers, .taken_count = 0};
  double values[VALUE_COUNT];
  clear_values(values);
  enum prng_status status = prng_fill_between(next_number, &list, 0.0, 4.0, values, VALUE_COUNT);
  size_t written_count = count_written(values, 2);
  bool are_first_right = (values[0] == 2.0 && values[1] == 1.0);
  bool is_refused = (status == PRNG_CALLBACK_FAILED && list.taken_count == 3);
  return unit_test_report("prng_fill_between()", is_refused && are_first_right && written_count == 0, wrong->name);
}

/**
 * Check a call without a generator, one without an array, and ones that need less.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_arguments(void) {
  struct number_list list = {.numbers = good_numbers, .taken_count = 0};
  double values[VALUE_COUNT];
  clear_values(values);
  enum prng_status status = prng_fill_between(NULL, &list, 0.0, 1.0, values, VALUE_COUNT);
  size_t written_count = count_written(values, 0);
  int failures = unit_test_report("prng_fill_between()", status == PRNG_BAD_ARGUMENT && written_count == 0, "no generator");
  status = prng_fill_between(next_number, &list, 0.0, 1.0, NULL, VALUE_COUNT);
  failures += unit_test_report("prng_fill_between()", status == PRNG_BAD_ARGUMENT && list.taken_count == 0, "no array");
  status = prng_fill_between(next_number, &list, 0.0, 1.0, values, 0);
  written_count = count_written(values, 0);
  failures += unit_test_report("prng_fill_between()", status == PRNG_OK && written_count == 0 && list.taken_count == 0, "no value at all");
  status = prng_fill_between(give_half, NULL, 0.0, 1.0, values, 1);
  written_count = count_written(values, 1);
  return failures + unit_test_report("prng_fill_between()", status == PRNG_OK && values[0] == 0.5 && written_count == 0, "a generator that needs no context");
}

/**
 * Fill an array with the generator of this library, and with one that nobody started.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_own_generator(void) {
  struct prng prng = prng_start(42);
  struct prng twin = prng;
  double values[DRAWN_COUNT];
  enum prng_status status = prng_fill_between(prng_uniform, &prng, -0.5, 0.5, values, DRAWN_COUNT);
  int wrong_count = 0;
  for (size_t i = 0; i < DRAWN_COUNT; i++) {
    double number = prng_next_double(&twin);
    wrong_count += (values[i] == number - 0.5) ? 0 : 1;
  }
  int failures = unit_test_report("prng_fill_between()", status == PRNG_OK && wrong_count == 0, "1,000 numbers of prng_uniform()");
  struct prng nobody = {.state = {0}};
  clear_values(values);
  status = prng_fill_between(prng_uniform, &nobody, -0.5, 0.5, values, VALUE_COUNT);
  size_t written_count = count_written(values, 0);
  return failures + unit_test_report("prng_fill_between()", status == PRNG_CALLBACK_FAILED && written_count == 0, "a generator that nobody started");
}

/** {@inheritdoc} */
int run_fill_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_fills) / sizeof(known_fills[0]); i++) {
    failures += check_known_fill(&known_fills[i]);
  }
  for (size_t i = 0; i < sizeof(refused_limits) / sizeof(refused_limits[0]); i++) {
    failures += check_refused_limits(&refused_limits[i]);
  }
  for (size_t i = 0; i < sizeof(wrong_numbers) / sizeof(wrong_numbers[0]); i++) {
    failures += check_wrong_number(&wrong_numbers[i]);
  }
  failures += check_arguments();
  failures += check_own_generator();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
