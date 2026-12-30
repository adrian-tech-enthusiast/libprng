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
 * @file refusal_unit_tests.c
 * @brief The unit tests of what the library refuses.
 *
 * After each refusal, the generator and the array have to be as they were.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/prng.h"
#include "refusal_unit_tests.h"

/**
 * The number of entries in the arrays here.
 */
#define ENTRY_COUNT 3

/**
 * The largest array of numbers that can exist, and the largest one of bytes. A size_t and a
 * double have the same size here.
 */
#define MOST_NUMBERS (PTRDIFF_MAX / sizeof(size_t))
#define MOST_BYTES ((size_t)PTRDIFF_MAX)

/**
 * The seed of the generators here.
 */
#define SEED 3

/**
 * The outputs that show the whole state of a generator: it has as many words.
 */
#define STATE_OUTPUTS 4

/**
 * The entries before each call.
 */
static const size_t first_entries[ENTRY_COUNT] = {0, 1, 2};

/**
 * Good weights for them.
 */
static const double good_weights[ENTRY_COUNT] = {1.0, 2.0, 3.0};

/**
 * A pool that prng_sample() has to refuse.
 */
struct refused_sample {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number of entries that the call gives.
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
};

/**
 * The refused pools of prng_sample().
 */
static const struct refused_sample refused_samples[] = {
  {"a sample larger than its pool", ENTRY_COUNT, ENTRY_COUNT + 1},
  {"a pool of (size_t)-1 entries", SIZE_MAX, 1},
  {"a pool with one entry more than can exist", MOST_NUMBERS + 1, 1},
  {"the same without a draw", MOST_NUMBERS + 1, 0},
};

/**
 * An array that prng_shuffle() has to refuse.
 */
struct refused_shuffle {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number of entries that the call gives.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The size of an entry.
   *
   * @var size_t item_size.
   */
  size_t item_size;
};

/**
 * The refused arrays of prng_shuffle(). The bytes of the third one wrap around to 16.
 */
static const struct refused_shuffle refused_shuffles[] = {
  {"entries without a size", ENTRY_COUNT, 0},
  {"no entries without a size", 0, 0},
  {"entries whose bytes don't fit into a size_t", SIZE_MAX / 8 + 3, 8},
  {"(size_t)-1 entries of one byte", SIZE_MAX, 1},
  {"one byte more than can exist", MOST_BYTES + 1, 1},
};

/**
 * Weights and a sample that prng_sample_weighted() has to refuse.
 */
struct refused_weights {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The weights of the three entries.
   *
   * @var double weights[ENTRY_COUNT].
   */
  double weights[ENTRY_COUNT];

  /**
   * The size of the sample.
   *
   * @var size_t sample_size.
   */
  size_t sample_size;
};

/**
 * The refused weights and samples.
 */
static const struct refused_weights refused_weights[] = {
  {"a sample larger than its weighted pool", {1.0, 1.0, 1.0}, 4},
  {"a sample larger than the number of weights above 0", {1.0, 0.0, 1.0}, 3},
  {"one entry when every weight is 0", {0.0, 0.0, 0.0}, 1},
  {"a weight below 0", {1.0, 5.0, -0.5}, 1},
  {"a weight below 0 without a draw", {1.0, 5.0, -0.5}, 0},
  {"an infinite weight", {1.0, INFINITY, 1.0}, 1},
  {"a weight of minus infinity", {-INFINITY, 1.0, 1.0}, 1},
  {"a weight that is not a number", {1.0, 1.0, NAN}, 1},
  {"weights whose sum is too large for a double", {DBL_MAX, 1.0, DBL_MAX}, 1},
  {"weights whose sum is the first double above DBL_MAX / 2", {0x1p1022, 0.0, 0x1p1022}, 1},
};

/**
 * A pool that prng_sample_weighted() has to refuse, whatever its weights are.
 */
struct refused_pool {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The pool.
   *
   * @var struct prng_weighted_pool pool.
   */
  struct prng_weighted_pool pool;
};

/**
 * Tell whether a generator is as right after SEED: another one with this seed gives the same
 * outputs.
 *
 * @param struct prng *prng
 *   The generator. The outputs are taken from it.
 *
 * @return int
 *   1 when it is, otherwise 0, also without a generator.
 */
static int is_untouched(struct prng *prng) {
  struct prng *twin = prng_create(SEED);
  int different_count = (prng == NULL || twin == NULL) ? 1 : 0;
  for (int i = 0; i < STATE_OUTPUTS; i++) {
    uint64_t output = prng_next(prng);
    uint64_t expected = prng_next(twin);
    different_count += (output == expected) ? 0 : 1;
  }
  prng_destroy(twin);
  return different_count == 0;
}

/**
 * Check that a call was refused, and that the generator and the array are as they were.
 *
 * @param const char *name
 *   What was refused.
 * @param int status
 *   What the refused call gave.
 * @param struct prng *prng
 *   The generator, which started with SEED. It is seeded again afterwards.
 * @param const size_t *entries
 *   The array, which started with the first entries.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_unchanged(const char *name, int status, struct prng *prng, const size_t *entries) {
  int is_generator_same = is_untouched(prng);
  int seed_status = prng_seed(prng, SEED);
  int difference = memcmp(entries, first_entries, ENTRY_COUNT * sizeof(*entries));
  int is_unchanged = is_generator_same != 0 && seed_status == 0 && difference == 0;
  return unit_test_report(name, status == 1 && is_unchanged != 0, "it is refused, and nothing changes");
}

/**
 * Check every refused pool of prng_sample().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_samples(void) {
  struct prng *prng = prng_create(SEED);
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  int failures = 0;
  for (size_t i = 0; i < sizeof(refused_samples) / sizeof(refused_samples[0]); i++) {
    const struct refused_sample *refused = &refused_samples[i];
    int status = prng_sample(prng, entries, refused->pool_size, refused->sample_size);
    failures += check_unchanged(refused->name, status, prng, entries);
  }
  prng_destroy(prng);
  return failures;
}

/**
 * Check every refused array of prng_shuffle().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_shuffles(void) {
  struct prng *prng = prng_create(SEED);
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  int failures = 0;
  for (size_t i = 0; i < sizeof(refused_shuffles) / sizeof(refused_shuffles[0]); i++) {
    const struct refused_shuffle *refused = &refused_shuffles[i];
    int status = prng_shuffle(prng, entries, refused->count, refused->item_size);
    failures += check_unchanged(refused->name, status, prng, entries);
  }
  prng_destroy(prng);
  return failures;
}

/**
 * Check that prng_sample_weighted() refuses a pool.
 *
 * @param const char *name
 *   What is wrong with it.
 * @param const struct prng_weighted_pool *pool
 *   The pool.
 * @param size_t sample_size
 *   The size of the sample.
 * @param const size_t *entries
 *   The array of the pool, also when the pool doesn't have it. It holds the first entries.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_refused_pool(const char *name, const struct prng_weighted_pool *pool, size_t sample_size, const size_t *entries) {
  struct prng *prng = prng_create(SEED);
  int status = prng_sample_weighted(prng, pool, sample_size);
  int failures = check_unchanged(name, status, prng, entries);
  prng_destroy(prng);
  return failures;
}

/**
 * Check every refused weight, and every refused sample.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_weights(void) {
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  int failures = 0;
  for (size_t i = 0; i < sizeof(refused_weights) / sizeof(refused_weights[0]); i++) {
    const struct refused_weights *refused = &refused_weights[i];
    struct prng_weighted_pool pool = {.weights = refused->weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = ENTRY_COUNT};
    failures += check_refused_pool(refused->name, &pool, refused->sample_size, entries);
  }
  return failures;
}

/**
 * Check weights whose sum is finite in the order of the call, and infinite in the one that a
 * draw of the sixth entry leaves.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_order_of_large_weights(void) {
  const double weights[] = {0x1p1023, 0x1.8p969, 0x1.8p969, 0x1.8p969, 0x1.8p969, 0x1p971, 0x1p1023 - 0x1p972};
  size_t entries[] = {0, 1, 2, 3, 4, 5, 6};
  double sum = 0.0;
  for (size_t i = 0; i < 7; i++) {
    sum += weights[i];
  }
  const size_t entries_left[] = {1, 2, 3, 4, 0, 6};
  double next_sum = 0.0;
  for (size_t i = 0; i < 6; i++) {
    next_sum += weights[entries_left[i]];
  }
  int failures = unit_test_report("the large weights", sum == DBL_MAX && next_sum > DBL_MAX, "only another order gives an infinite sum");
  struct prng_weighted_pool pool = {.weights = weights, .weight_count = 7, .entries = entries, .entry_count = 7};
  return failures + check_refused_pool("weights whose sum is infinite in another order", &pool, 2, entries);
}

/**
 * Check every pool without an array, or with a wrong count. No entry is drawn, so the pool
 * alone is what the call refuses.
 *
 * The last pool is refused without its check too, because what stands behind the entries is
 * hardly ever an index. Only AddressSanitizer sees then that it was read.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_pools(void) {
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  const struct refused_pool refused_pools[] = {
    {"a pool without weights", {.weights = NULL, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = ENTRY_COUNT}},
    {"a pool without entries", {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = NULL, .entry_count = ENTRY_COUNT}},
    {"an empty pool without weights", {.weights = NULL, .weight_count = 0, .entries = entries, .entry_count = 0}},
    {"an empty pool without an array of entries", {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = NULL, .entry_count = 0}},
    {"a last entry that is equal to the number of weights", {.weights = good_weights, .weight_count = ENTRY_COUNT - 1, .entries = entries, .entry_count = ENTRY_COUNT}},
    {"one weight more than can exist", {.weights = good_weights, .weight_count = MOST_NUMBERS + 1, .entries = entries, .entry_count = ENTRY_COUNT}},
    {"one entry more than can exist", {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = MOST_NUMBERS + 1}},
  };
  int failures = check_refused_pool("no pool", NULL, 0, entries);
  for (size_t i = 0; i < sizeof(refused_pools) / sizeof(refused_pools[0]); i++) {
    failures += check_refused_pool(refused_pools[i].name, &refused_pools[i].pool, 0, entries);
  }
  return failures;
}

/**
 * Check that the largest arrays that can exist are accepted. Nobody has one, so the calls
 * draw nothing, and touch nothing.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_largest_pool(void) {
  struct prng *prng = prng_create(SEED);
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  int status = prng_sample(prng, entries, MOST_NUMBERS, 0);
  prng_destroy(prng);
  return unit_test_report("prng_sample()", status == 0, "it accepts the largest pool that can exist");
}

/**
 * Check the calls with a status, when there is no generator.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_status_without_generator(void) {
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  struct prng_weighted_pool pool = {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = ENTRY_COUNT};
  int status = prng_seed(NULL, SEED);
  int failures = unit_test_report("prng_seed()", status == 1, "it refuses to work without a generator");
  status = prng_sample(NULL, entries, ENTRY_COUNT, 1);
  failures += unit_test_report("prng_sample()", status == 1, "it refuses to work without a generator");
  status = prng_sample_weighted(NULL, &pool, 1);
  failures += unit_test_report("prng_sample_weighted()", status == 1, "it refuses to work without a generator");
  status = prng_shuffle(NULL, entries, ENTRY_COUNT, sizeof(*entries));
  return failures + unit_test_report("prng_shuffle()", status == 1, "it refuses to work without a generator");
}

/**
 * Check that a missing generator is refused also where there is nothing to draw.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_nothing_without_generator(void) {
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  struct prng_weighted_pool pool = {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = 0};
  int status = prng_sample(NULL, entries, 0, 0);
  int failures = unit_test_report("prng_sample()", status == 1, "it refuses a missing generator for no entries too");
  status = prng_sample_weighted(NULL, &pool, 0);
  failures += unit_test_report("prng_sample_weighted()", status == 1, "it refuses a missing generator for no entries too");
  status = prng_shuffle(NULL, entries, 0, sizeof(*entries));
  return failures + unit_test_report("prng_shuffle()", status == 1, "it refuses a missing generator for no entries too");
}

/**
 * Check the calls that give a number, when there is no generator.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_number_without_generator(void) {
  prng_destroy(NULL);
  uint64_t output = prng_next(NULL);
  int failures = unit_test_report("prng_next()", output == 0, "it gives 0 without a generator");
  double number = prng_next_double(NULL);
  int is_missing = isnan(number);
  failures += unit_test_report("prng_next_double()", is_missing != 0, "it gives NAN without a generator");
  uint64_t drawn = prng_next_below(NULL, 6);
  return failures + unit_test_report("prng_next_below()", drawn == PRNG_NO_NUMBER, "it has no number without a generator");
}

/**
 * Check a sample and a shuffle without an array.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_array(void) {
  struct prng *prng = prng_create(SEED);
  int status = prng_sample(prng, NULL, ENTRY_COUNT, 1);
  int failures = check_unchanged("a sample without a pool", status, prng, first_entries);
  status = prng_sample(prng, NULL, 0, 0);
  failures += check_unchanged("a sample of no entries without a pool", status, prng, first_entries);
  status = prng_shuffle(prng, NULL, ENTRY_COUNT, sizeof(size_t));
  failures += check_unchanged("a shuffle without an array", status, prng, first_entries);
  status = prng_shuffle(prng, NULL, 0, sizeof(size_t));
  failures += check_unchanged("a shuffle of no entries without an array", status, prng, first_entries);
  prng_destroy(prng);
  return failures;
}

/**
 * Check a draw below 0.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_limit_zero(void) {
  struct prng *prng = prng_create(SEED);
  uint64_t drawn = prng_next_below(prng, 0);
  int status = (drawn == PRNG_NO_NUMBER) ? 1 : 0;
  int failures = check_unchanged("a draw below 0", status, prng, first_entries);
  prng_destroy(prng);
  return failures;
}

/** {@inheritdoc} */
int run_refusal_unit_tests(void) {
  int failures = check_refused_samples();
  failures += check_refused_shuffles();
  failures += check_refused_pools();
  failures += check_refused_weights();
  failures += check_order_of_large_weights();
  failures += check_largest_pool();
  failures += check_status_without_generator();
  failures += check_nothing_without_generator();
  failures += check_number_without_generator();
  failures += check_missing_array();
  failures += check_limit_zero();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
