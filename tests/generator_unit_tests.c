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
 * @file generator_unit_tests.c
 * @brief The unit tests of the seeds and the outputs.
 *
 * Every expected number in tests/ comes from a second program, written in Python from the
 * published algorithms alone. The code of the authors gives the outputs too: the function
 * next() of https://prng.di.unimi.it/splitmix.c with x set to the seed, whose first four
 * outputs go into s[0] to s[3] of https://prng.di.unimi.it/xoshiro256starstar.c. Its next()
 * gives the outputs then. The seed of a stream is an output of the first file, and prng.h has
 * the formula that makes a draw, a sample or an order out of the outputs.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <num_bits.h>
#include <test.h>
#include "../include/prng.h"
#include "generator_unit_tests.h"

/**
 * The number of known outputs for each seed.
 */
#define OUTPUT_COUNT 5

/**
 * The number of outputs of the long run.
 */
#define LONG_RUN 1000000

/**
 * The first outputs of a seed.
 */
struct known_outputs {

  /**
   * What the seed is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The seed.
   *
   * @var uint64_t seed.
   */
  uint64_t seed;

  /**
   * Its first outputs.
   *
   * @var uint64_t outputs[OUTPUT_COUNT].
   */
  uint64_t outputs[OUTPUT_COUNT];
};

/**
 * The smallest seed, the one of the README, and the largest one.
 */
static const struct known_outputs known_seeds[] = {
  {
    .name = "the seed 0",
    .seed = 0,
    .outputs = {
      UINT64_C(0x99ec5f36cb75f2b4),
      UINT64_C(0xbf6e1f784956452a),
      UINT64_C(0x1a5f849d4933e6e0),
      UINT64_C(0x6aa594f1262d2d2c),
      UINT64_C(0xbba5ad4a1f842e59),
    },
  },
  {
    .name = "the seed 42",
    .seed = 42,
    .outputs = {
      UINT64_C(0x15780b2e0c2ec716),
      UINT64_C(0x6104d9866d113a7e),
      UINT64_C(0xae17533239e499a1),
      UINT64_C(0xecb8ad4703b360a1),
      UINT64_C(0xfde6dc7fe2ec5e64),
    },
  },
  {
    .name = "the largest seed",
    .seed = UINT64_MAX,
    .outputs = {
      UINT64_C(0x8f5520d52a7ead08),
      UINT64_C(0xc476a018caa1802d),
      UINT64_C(0x81de31c0d260469e),
      UINT64_C(0xbf658d7e065f3c2f),
      UINT64_C(0x913593fda1bca32a),
    },
  },
};

/**
 * The seed of a stream.
 */
struct known_child {

  /**
   * What the case is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The seed that the streams have in common.
   *
   * @var uint64_t seed.
   */
  uint64_t seed;

  /**
   * The number of the stream.
   *
   * @var uint64_t index.
   */
  uint64_t index;

  /**
   * The seed of the stream.
   *
   * @var uint64_t expected.
   */
  uint64_t expected;
};

/**
 * The seeds of some streams. The number of the last stream wraps around to 0 in the formula.
 */
static const struct known_child known_children[] = {
  {"stream 0 of the seed 0", 0, 0, UINT64_C(0xe220a8397b1dcdaf)},
  {"stream 0 of the seed 42", 42, 0, UINT64_C(0xbdd732262feb6e95)},
  {"stream 1 of the seed 42", 42, 1, UINT64_C(0x28efe333b266f103)},
  {"the last stream of the seed 42", 42, UINT64_MAX, UINT64_C(0xa759ea27d4727622)},
  {"stream 3 of the largest seed", UINT64_MAX, 3, UINT64_C(0x6d1db36ccba982d2)},
};

/**
 * Tell whether the next outputs of a generator are the known ones.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const uint64_t *expected
 *   The known outputs.
 *
 * @return bool
 *   true when they are.
 */
static bool gives_outputs(struct prng *prng, const uint64_t *expected) {
  int wrong_count = 0;
  for (size_t i = 0; i < OUTPUT_COUNT; i++) {
    uint64_t output = prng_next(prng);
    wrong_count += (output == expected[i]) ? 0 : 1;
  }
  return wrong_count == 0;
}

/**
 * Check the first outputs of a seed: from a new generator, and from the same one when it was
 * started again.
 *
 * @param const struct known_outputs *known
 *   The seed and its outputs.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_seed(const struct known_outputs *known) {
  struct prng prng = prng_start(known->seed);
  bool is_right = gives_outputs(&prng, known->outputs);
  int failures = unit_test_report(known->name, is_right, "a new generator gives its known outputs");
  prng = prng_start(known->seed);
  is_right = gives_outputs(&prng, known->outputs);
  return failures + unit_test_report(known->name, is_right, "a used generator gives them after a new start");
}

/**
 * Check the generator of a stream: it is the one that the seed of the stream gives.
 *
 * @param const struct known_child *known
 *   The stream and its seed.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_stream(const struct known_child *known) {
  struct prng twin = prng_start(known->expected);
  uint64_t expected[OUTPUT_COUNT];
  for (size_t i = 0; i < OUTPUT_COUNT; i++) {
    expected[i] = prng_next(&twin);
  }
  struct prng prng = prng_start_stream(known->seed, known->index);
  bool is_right = gives_outputs(&prng, expected);
  return unit_test_report("prng_start_stream()", is_right, known->name);
}

/**
 * Check a million outputs. Each one is mixed into one number, so a single wrong output, or
 * two that change places, give another number.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_long_run(void) {
  struct prng prng = prng_start(42);
  uint64_t mixed = 0;
  for (int i = 0; i < LONG_RUN; i++) {
    uint64_t rotated = num_rotate_left64(mixed, 1);
    mixed = rotated ^ prng_next(&prng);
  }
  return unit_test_report("prng_next()", mixed == UINT64_C(0x9957c03c2e74397c), "a million outputs are right");
}

/**
 * Check that a copy of a generator goes on as the first one does, and that neither one changes the
 * other.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_copy(void) {
  struct prng prng = prng_start(42);
  struct prng copy = prng;
  bool is_first_right = gives_outputs(&prng, known_seeds[1].outputs);
  bool is_copy_right = gives_outputs(&copy, known_seeds[1].outputs);
  return unit_test_report("struct prng", is_first_right && is_copy_right, "a copy gives the same outputs");
}

/** {@inheritdoc} */
int run_generator_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_seeds) / sizeof(known_seeds[0]); i++) {
    failures += check_seed(&known_seeds[i]);
  }
  for (size_t i = 0; i < sizeof(known_children) / sizeof(known_children[0]); i++) {
    const struct known_child *known = &known_children[i];
    uint64_t seed = prng_child_seed(known->seed, known->index);
    failures += unit_test_report("prng_child_seed()", seed == known->expected, known->name);
    failures += check_stream(known);
  }
  failures += check_long_run();
  failures += check_copy();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
