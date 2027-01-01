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
 * @file weighted_sample_unit_tests.c
 * @brief The unit tests of the samples by weight.
 *
 * generator_unit_tests.c says where the known samples come from. No seed is known that gives
 * the largest output, so one test writes the state that gives it.
 */

#include <float.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/prng.h"
#include "entries.h"
#include "frequency.h"
#include "next_output.h"
#include "weighted_sample_unit_tests.h"

/**
 * The most entries of a pool here.
 */
#define LARGEST_POOL 10

/**
 * The samples whose frequency is counted: 2 of 4 entries.
 */
#define PAIR_POOL 4
#define PAIR_TRIALS 1000000

/**
 * The draws from two equal weights whose sum is small.
 */
#define SMALL_SUM_TRIALS 1000000

/**
 * The samples of the smallest weight.
 */
#define SMALLEST_TRIALS 100

/**
 * The weights 1 to 4, whose sum is 10.
 */
static const double small_weights[PAIR_POOL] = {1.0, 2.0, 3.0, 4.0};

/**
 * Weights that aren't whole numbers. One of them is 0.
 */
static const double mixed_weights[LARGEST_POOL] = {1.0 / 3.0, 0.1, 0.2, 0.7, 1.0 / 7.0, 2.5, 1e-3, 0.0, 11.0, 0.9};

/**
 * Weights so far from each other that each one is lost in the sum with the one before.
 */
static const double distant_weights[] = {1e300, 1.0, 1e-300, DBL_TRUE_MIN};

/**
 * Weights whose sum is the largest one that is allowed, DBL_MAX / 2.
 */
static const double large_weights[] = {DBL_MAX / 4.0, DBL_MAX / 8.0, DBL_MAX / 8.0};

/**
 * Two weights with zeros around them.
 */
static const double weights_with_zeros[] = {0.0, 1.0, 0.0, 1.0, 0.0};

/**
 * Weights of which one is wrong, but no entry uses it.
 */
static const double partly_wrong_weights[] = {1.0, -1.0, 2.0, 3.0};

/**
 * One known sample.
 */
struct known_weighted_sample {

  /**
   * What the case is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The seed of the generator.
   *
   * @var uint64_t seed.
   */
  uint64_t seed;

  /**
   * The weights.
   *
   * @var const double *weights.
   */
  const double *weights;

  /**
   * The number of weights.
   *
   * @var size_t weight_count.
   */
  size_t weight_count;

  /**
   * The number of entries in the pool.
   *
   * @var size_t pool_size.
   */
  size_t pool_size;

  /**
   * The size of the sample.
   *
   * @var size_t sample_size.
   */
  size_t sample_size;

  /**
   * The pool before the call.
   *
   * @var size_t entries[LARGEST_POOL].
   */
  size_t entries[LARGEST_POOL];

  /**
   * The pool after it.
   *
   * @var size_t expected[LARGEST_POOL].
   */
  size_t expected[LARGEST_POOL];

  /**
   * The output after the sample: it shows how many outputs the sample took.
   *
   * @var uint64_t next_output.
   */
  uint64_t next_output;
};

/**
 * The known samples.
 */
static const struct known_weighted_sample known_samples[] = {
  {"2 of 4 with the seed 0", 0, small_weights, 4, 4, 2, {0, 1, 2, 3}, {3, 2, 1, 0}, UINT64_C(0x1a5f849d4933e6e0)},
  {"2 of 4 with the seed 42", 42, small_weights, 4, 4, 2, {0, 1, 2, 3}, {0, 2, 1, 3}, UINT64_C(0xae17533239e499a1)},
  {"all 4 with the seed 42", 42, small_weights, 4, 4, 4, {0, 1, 2, 3}, {0, 2, 3, 1}, UINT64_C(0xfde6dc7fe2ec5e64)},
  {"4 of 10", 12345, mixed_weights, 10, 10, 4, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {8, 3, 9, 4, 1, 5, 6, 7, 0, 2}, UINT64_C(0x8e2076aeed51c648)},
  {"all 9 of 10 that have a weight", 7, mixed_weights, 10, 10, 9, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {8, 5, 9, 2, 3, 4, 0, 1, 6, 7}, UINT64_C(0x26dd6ba0018e0163)},
  {"2 of the entries 9, 3 and 5", 1, mixed_weights, 10, 3, 2, {9, 3, 5}, {5, 9, 3}, UINT64_C(0x92f89756082a4514)},
  {"2 of 3, when a weight below 0 has no entry", 0, partly_wrong_weights, 4, 3, 2, {0, 2, 3}, {3, 0, 2}, UINT64_C(0x1a5f849d4933e6e0)},
  {"both weights between zeros", 11, weights_with_zeros, 5, 5, 2, {0, 1, 2, 3, 4}, {1, 3, 2, 0, 4}, UINT64_C(0x3ec96828463614ad)},
  {"both weights between zeros, the last one first", 0, weights_with_zeros, 5, 5, 2, {0, 1, 2, 3, 4}, {3, 1, 2, 0, 4}, UINT64_C(0x1a5f849d4933e6e0)},
  {"weights from 1e300 to the smallest double", 3, distant_weights, 4, 4, 4, {0, 1, 2, 3}, {0, 1, 2, 3}, UINT64_C(0x6cb24c8fb224980a)},
  {"weights whose sum is the largest one", 5, large_weights, 3, 3, 3, {0, 1, 2}, {0, 2, 1}, UINT64_C(0xd2511e20de933bc5)},
  {"none of 4", 42, small_weights, 4, 4, 0, {0, 1, 2, 3}, {0, 1, 2, 3}, UINT64_C(0x15780b2e0c2ec716)},
  {"none of an empty pool that has weights", 42, small_weights, 4, 0, 0, {0}, {0}, UINT64_C(0x15780b2e0c2ec716)},
};

/**
 * Check one known sample, and how many outputs it takes.
 *
 * @param const struct known_weighted_sample *known
 *   The sample.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_known_sample(const struct known_weighted_sample *known) {
  size_t entries[LARGEST_POOL];
  memcpy(entries, known->entries, sizeof(entries));
  struct prng_weighted_pool pool = {.weights = known->weights, .weight_count = known->weight_count, .entries = entries, .entry_count = known->pool_size};
  struct prng prng = prng_start(known->seed);
  enum prng_status status = prng_sample_weighted(&prng, &pool, known->sample_size);
  uint64_t output = prng_next(&prng);
  int difference = memcmp(entries, known->expected, LARGEST_POOL * sizeof(entries[0]));
  return unit_test_report(known->name, status == PRNG_OK && difference == 0 && output == known->next_output, "the sample is the known one");
}

/**
 * Check one known sample of all weights without a pool, and how many outputs it takes.
 *
 * @param const struct known_weighted_sample *known
 *   The sample, whose pool holds every index in order.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_known_places(const struct known_weighted_sample *known) {
  size_t places[LARGEST_POOL];
  memcpy(places, known->entries, sizeof(places));
  struct prng prng = prng_start(known->seed);
  enum prng_status status = prng_sample_weighted_places(&prng, known->weights, known->weight_count, places, known->sample_size);
  uint64_t output = prng_next(&prng);

  // Nothing is written behind the sample.
  int wrong_count = 0;
  for (size_t i = 0; i < LARGEST_POOL; i++) {
    size_t expected = (i < known->sample_size) ? known->expected[i] : known->entries[i];
    wrong_count += (places[i] == expected) ? 0 : 1;
  }
  return unit_test_report("prng_sample_weighted_places()", status == PRNG_OK && wrong_count == 0 && output == known->next_output, known->name);
}

/**
 * Tell whether the pool of a known sample holds the index of each weight, in order.
 *
 * @param const struct known_weighted_sample *known
 *   The sample.
 *
 * @return bool
 *   true when it does.
 */
static bool has_whole_pool(const struct known_weighted_sample *known) {
  size_t in_order_count = 0;
  while (in_order_count < known->pool_size && known->entries[in_order_count] == in_order_count) {
    in_order_count++;
  }
  return in_order_count == known->weight_count;
}

/**
 * Give the chance of an ordered pair: w1 / 10 * w2 / (10 - w1), for the weights 1 to 4.
 *
 * @param size_t first
 *   The entry that is drawn first.
 * @param size_t second
 *   The one that is drawn next.
 *
 * @return double
 *   The chance. 0 for the same entry twice.
 */
static double pair_chance(size_t first, size_t second) {
  if (first == second) {
    return 0.0;
  }
  double first_chance = small_weights[first] / 10.0;
  double rest = 10.0 - small_weights[first];
  double second_chance = small_weights[second] / rest;
  return first_chance * second_chance;
}

/**
 * Check that every ordered pair out of four entries comes up as often as its weights say.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_pairs(void) {
  long counts[PAIR_POOL * PAIR_POOL] = {0};
  struct prng prng = prng_start(2);
  int refused_count = 0;
  for (long i = 0; i < PAIR_TRIALS; i++) {
    size_t entries[PAIR_POOL];
    fill_entries(entries, PAIR_POOL);
    struct prng_weighted_pool pool = {.weights = small_weights, .weight_count = PAIR_POOL, .entries = entries, .entry_count = PAIR_POOL};
    enum prng_status status = prng_sample_weighted(&prng, &pool, 2);
    refused_count += (status == PRNG_OK) ? 0 : 1;
    counts[entries[0] * PAIR_POOL + entries[1]]++;
  }
  double chances[PAIR_POOL * PAIR_POOL];
  for (size_t i = 0; i < PAIR_POOL * PAIR_POOL; i++) {
    chances[i] = pair_chance(i / PAIR_POOL, i % PAIR_POOL);
  }
  size_t unlikely_count = count_unlikely(counts, chances, PAIR_POOL * PAIR_POOL, PAIR_TRIALS);
  return unit_test_report("prng_sample_weighted()", refused_count == 0 && unlikely_count == 0, "each of the 12 ordered pairs comes up by its weights");
}

/**
 * Check that the smallest weight of all is drawn, and never one of the zeros around it.
 *
 * Rounding can make the target as large as this weight, so no sum so far is above it.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_smallest_weight(void) {
  const double weights[] = {0.0, DBL_TRUE_MIN, 0.0};
  struct prng prng = prng_start(13);
  int wrong_count = 0;
  for (int i = 0; i < SMALLEST_TRIALS; i++) {
    size_t entries[] = {0, 1, 2};
    struct prng_weighted_pool pool = {.weights = weights, .weight_count = 3, .entries = entries, .entry_count = 3};
    enum prng_status status = prng_sample_weighted(&prng, &pool, 1);
    wrong_count += (status == PRNG_OK && entries[0] == 1) ? 0 : 1;
  }
  return unit_test_report("prng_sample_weighted()", wrong_count == 0, "it finds the smallest weight between two zeros");
}

/**
 * Two equal weights, and how often the first one is drawn.
 */
struct small_sum_case {

  /**
   * What the case is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Each of the two weights.
   *
   * @var double weight.
   */
  double weight;

  /**
   * The chance of the first one.
   *
   * @var double first_chance.
   */
  double first_chance;
};

/**
 * The smallest sum with right chances, and the smallest one of all. That one is 2 times the
 * smallest double, so a target is 0, 1 or 2 times it. Only a number up to 0.25 becomes 0,
 * where the first weight is drawn.
 */
static const struct small_sum_case small_sums[] = {
  {"two weights whose sum is DBL_MIN", DBL_MIN / 2.0, 0.5},
  {"two weights that are the smallest double", DBL_TRUE_MIN, 0.25},
};

/**
 * Check how often the first one of two equal weights is drawn.
 *
 * @param const struct small_sum_case *small_sum
 *   The weights and the chance.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_small_sum(const struct small_sum_case *small_sum) {
  const double weights[] = {small_sum->weight, small_sum->weight};
  const double chances[] = {small_sum->first_chance, 1.0 - small_sum->first_chance};
  long counts[] = {0, 0};
  struct prng prng = prng_start(19);
  int refused_count = 0;
  for (long i = 0; i < SMALL_SUM_TRIALS; i++) {
    size_t entries[] = {0, 1};
    struct prng_weighted_pool pool = {.weights = weights, .weight_count = 2, .entries = entries, .entry_count = 2};
    enum prng_status status = prng_sample_weighted(&prng, &pool, 1);
    refused_count += (status == PRNG_OK) ? 0 : 1;
    counts[entries[0]]++;
  }
  size_t unlikely_count = count_unlikely(counts, chances, 2, SMALL_SUM_TRIALS);
  return unit_test_report(small_sum->name, refused_count == 0 && unlikely_count == 0, "the first one is drawn as often as the header says");
}

/**
 * Check that the weights are added in the order of their entries.
 *
 * The weight 1 comes first, and eight weights of 2^-53 follow. In this order each small one
 * is lost, so the sum is 1. The largest output gives a target a little below it, which is
 * the first entry. In another order the small ones count, and the target is above 1.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_order_of_sum(void) {
  const double weights[] = {1.0, 0x1p-53, 0x1p-53, 0x1p-53, 0x1p-53, 0x1p-53, 0x1p-53, 0x1p-53, 0x1p-53};
  size_t entries[] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
  struct prng_weighted_pool pool = {.weights = weights, .weight_count = 9, .entries = entries, .entry_count = 9};
  struct prng prng;
  set_next_output(&prng, UINT64_MAX);
  enum prng_status status = prng_sample_weighted(&prng, &pool, 1);
  return unit_test_report("prng_sample_weighted()", status == PRNG_OK && entries[0] == 0, "it adds the weights in the order of their entries");
}

/**
 * Check that an index that stands in the pool twice can be drawn twice.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_index_twice(void) {
  // The entry 0 has the weight 0, so only the index 1 can be drawn.
  const double weights[] = {0.0, 1.0};
  size_t entries[] = {1, 0, 1};
  struct prng_weighted_pool pool = {.weights = weights, .weight_count = 2, .entries = entries, .entry_count = 3};
  struct prng prng = prng_start(23);
  enum prng_status status = prng_sample_weighted(&prng, &pool, 2);
  bool is_twice = (entries[0] == 1 && entries[1] == 1);
  return unit_test_report("prng_sample_weighted()", status == PRNG_OK && is_twice, "an index that stands in the pool twice is drawn twice");
}

/**
 * Check that three calls for one entry give the same as one call for three, as the header
 * says for weights that change in between.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_single_draws(void) {
  size_t expected[LARGEST_POOL];
  fill_entries(expected, LARGEST_POOL);
  struct prng_weighted_pool whole = {.weights = mixed_weights, .weight_count = LARGEST_POOL, .entries = expected, .entry_count = LARGEST_POOL};
  struct prng prng = prng_start(17);
  enum prng_status status = prng_sample_weighted(&prng, &whole, 3);
  int refused_count = (status == PRNG_OK) ? 0 : 1;

  size_t entries[LARGEST_POOL];
  fill_entries(entries, LARGEST_POOL);
  struct prng_weighted_pool rest = {.weights = mixed_weights, .weight_count = LARGEST_POOL, .entries = entries, .entry_count = LARGEST_POOL};
  prng = prng_start(17);
  for (int i = 0; i < 3; i++) {
    status = prng_sample_weighted(&prng, &rest, 1);
    refused_count += (status == PRNG_OK) ? 0 : 1;
    rest.entries++;
    rest.entry_count--;
  }
  int difference = memcmp(entries, expected, LARGEST_POOL * sizeof(entries[0]));
  return unit_test_report("prng_sample_weighted()", refused_count == 0 && difference == 0, "three calls for one entry give the same as one call for three");
}

/** {@inheritdoc} */
int run_weighted_sample_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_samples) / sizeof(known_samples[0]); i++) {
    failures += check_known_sample(&known_samples[i]);
    failures += has_whole_pool(&known_samples[i]) ? check_known_places(&known_samples[i]) : 0;
  }
  failures += check_pairs();
  for (size_t i = 0; i < sizeof(small_sums) / sizeof(small_sums[0]); i++) {
    failures += check_small_sum(&small_sums[i]);
  }
  failures += check_smallest_weight();
  failures += check_order_of_sum();
  failures += check_index_twice();
  failures += check_single_draws();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
