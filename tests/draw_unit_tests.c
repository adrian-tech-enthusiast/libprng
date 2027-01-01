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
 * @file draw_unit_tests.c
 * @brief The unit tests of prng_next_double() and prng_next_below().
 *
 * No seed is known that gives an output at the exact edge of a rule. So some of these tests
 * write the state that gives it. generator_unit_tests.c says where
 * the known draws come from.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <test.h>
#include "../include/prng.h"
#include "draw_unit_tests.h"
#include "next_output.h"

/**
 * The number of known draws for each limit.
 */
#define DRAW_COUNT 5

/**
 * An output, and the double that it becomes.
 */
struct double_case {

  /**
   * The output.
   *
   * @var uint64_t output.
   */
  uint64_t output;

  /**
   * The double.
   *
   * @var double expected.
   */
  double expected;

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The doubles at both ends, and around the lowest bit that counts.
 */
static const struct double_case double_cases[] = {
  {0, 0.0, "prng_next_double(): the smallest output gives 0"},
  {0x7FF, 0.0, "prng_next_double(): the lowest 11 bits don't count"},
  {0x800, 0x1.0p-53, "prng_next_double(): the bit above them gives 2^-53"},
  {UINT64_MAX, 1.0 - 0x1.0p-53, "prng_next_double(): the largest output gives the last double below 1"},
};

/**
 * A limit, and the outputs around the edge where a draw rejects them.
 */
struct edge_case {

  /**
   * The limit.
   *
   * @var uint64_t limit.
   */
  uint64_t limit;

  /**
   * How many of the lowest outputs are rejected: 2^64 mod limit.
   *
   * @var uint64_t rejected_count.
   */
  uint64_t rejected_count;

  /**
   * What the case is.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The limits. With a power of two, no output is rejected.
 */
static const struct edge_case edge_cases[] = {
  {6, 4, "a draw below 6"},
  {1000, 616, "a draw below 1000"},
  {(UINT64_C(1) << 63) - 1, 2, "a draw below 2^63 - 1"},
  {UINT64_C(1) << 63, 0, "a draw below 2^63"},
  {(UINT64_C(1) << 63) + 1, (UINT64_C(1) << 63) - 1, "a draw below 2^63 + 1"},
  {UINT64_MAX, 1, "a draw below the largest limit"},
};

/**
 * The first draws below a limit, with the seed 42.
 */
struct known_draws {

  /**
   * What the limit is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The limit.
   *
   * @var uint64_t limit.
   */
  uint64_t limit;

  /**
   * The draws.
   *
   * @var uint64_t draws[DRAW_COUNT].
   */
  uint64_t draws[DRAW_COUNT];

  /**
   * The output after them: it shows how many outputs the draws took.
   *
   * @var uint64_t next_output.
   */
  uint64_t next_output;
};

/**
 * The known draws. For the limit of 2^63 + 1, almost every second output is rejected. For
 * the limit of 1, none is taken.
 */
static const struct known_draws known_limits[] = {
  {
    .name = "draws below 1",
    .limit = 1,
    .draws = {0, 0, 0, 0, 0},
    .next_output = UINT64_C(0x15780b2e0c2ec716),
  },
  {
    .name = "draws below 2",
    .limit = 2,
    .draws = {0, 0, 1, 1, 0},
    .next_output = UINT64_C(0xc50da53101795238),
  },
  {
    .name = "draws below 6",
    .limit = 6,
    .draws = {0, 0, 5, 5, 4},
    .next_output = UINT64_C(0xc50da53101795238),
  },
  {
    .name = "draws below 1000",
    .limit = 1000,
    .draws = {742, 102, 9, 193, 476},
    .next_output = UINT64_C(0xc50da53101795238),
  },
  {
    .name = "draws below 2^63 + 1",
    .limit = (UINT64_C(1) << 63) + 1,
    .draws = {
      UINT64_C(3321214725393783200),
      UINT64_C(7834202072327348384),
      UINT64_C(9072180941210541667),
      UINT64_C(4975814793210974775),
      UINT64_C(4044606872079424945),
    },
    .next_output = UINT64_C(0xd99a2743ebe60087),
  },
  {
    .name = "draws below the largest limit",
    .limit = UINT64_MAX,
    .draws = {
      UINT64_C(1546998764402558742),
      UINT64_C(6990951692964543102),
      UINT64_C(12544586762248559009),
      UINT64_C(17057574109182124193),
      UINT64_C(18295552978065317476),
    },
    .next_output = UINT64_C(0xc50da53101795238),
  },
};

/**
 * The first doubles with the seed 42.
 */
static const double known_doubles[] = {0x1.5780b2e0c2ec0p-4, 0x1.84136619b444ep-2, 0x1.5c2ea66473c93p-1};

/**
 * Check that an output becomes the double of its case.
 *
 * @param const struct double_case *value
 *   The case.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_double(const struct double_case *value) {
  struct prng prng;
  set_next_output(&prng, value->output);
  uint64_t output = prng_next(&prng);
  int failures = unit_test_report(value->name, output == value->output, "the state gives the output");
  set_next_output(&prng, value->output);
  double number = prng_next_double(&prng);
  return failures + unit_test_value(value->name, number, value->expected, 0.0);
}

/**
 * Check the first doubles of a seed. Each one takes one output.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_known_doubles(void) {
  struct prng prng = prng_start(42);
  struct prng twin = prng;
  int wrong_count = 0;
  int wrong_uniform_count = 0;
  for (size_t i = 0; i < sizeof(known_doubles) / sizeof(known_doubles[0]); i++) {
    double number = prng_next_double(&prng);
    wrong_count += (number == known_doubles[i]) ? 0 : 1;
    double uniform = prng_uniform(&twin);
    wrong_uniform_count += (uniform == known_doubles[i]) ? 0 : 1;
  }
  int failures = unit_test_report("prng_next_double()", wrong_count == 0, "the first doubles are the known ones");
  return failures + unit_test_report("prng_uniform()", wrong_uniform_count == 0, "the first doubles are the known ones");
}

/**
 * Check the first output that is taken, and the last one that is rejected: for that one,
 * the next output counts.
 *
 * @param const struct edge_case *edge
 *   The limit and its edge.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_edge(const struct edge_case *edge) {
  struct prng prng;
  set_next_output(&prng, edge->rejected_count);
  uint64_t drawn = prng_next_below(&prng, edge->limit);
  uint64_t expected = edge->rejected_count % edge->limit;
  int failures = unit_test_report(edge->name, drawn == expected, "the first output behind the edge is taken");
  if (edge->rejected_count == 0) {
    return failures;
  }

  // The twin takes the rejected output away first.
  struct prng twin;
  set_next_output(&prng, edge->rejected_count - 1);
  set_next_output(&twin, edge->rejected_count - 1);
  uint64_t rejected = prng_next(&twin);
  expected = prng_next_below(&twin, edge->limit);
  drawn = prng_next_below(&prng, edge->limit);
  bool is_right = (rejected == edge->rejected_count - 1 && drawn == expected);
  return failures + unit_test_report(edge->name, is_right, "the last output before the edge is rejected");
}

/**
 * Check the first draws below a limit, and how many outputs they take.
 *
 * @param const struct known_draws *known
 *   The limit and its draws.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_known_draws(const struct known_draws *known) {
  struct prng prng = prng_start(42);
  int wrong_count = 0;
  for (size_t i = 0; i < DRAW_COUNT; i++) {
    uint64_t drawn = prng_next_below(&prng, known->limit);
    wrong_count += (drawn == known->draws[i]) ? 0 : 1;
  }
  uint64_t output = prng_next(&prng);
  return unit_test_report(known->name, wrong_count == 0 && output == known->next_output, "they are the known ones");
}

/** {@inheritdoc} */
int run_draw_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(double_cases) / sizeof(double_cases[0]); i++) {
    failures += check_double(&double_cases[i]);
  }
  failures += check_known_doubles();
  for (size_t i = 0; i < sizeof(edge_cases) / sizeof(edge_cases[0]); i++) {
    failures += check_edge(&edge_cases[i]);
  }
  for (size_t i = 0; i < sizeof(known_limits) / sizeof(known_limits[0]); i++) {
    failures += check_known_draws(&known_limits[i]);
  }
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
