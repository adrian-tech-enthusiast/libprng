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
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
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
 * Room for the line of a check.
 */
#define NAME_SIZE 96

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

  /**
   * What the call has to say.
   *
   * @var enum prng_status expected.
   */
  enum prng_status expected;
};

/**
 * The refused pools of prng_sample().
 */
static const struct refused_sample refused_samples[] = {
  {"a sample larger than its pool", ENTRY_COUNT, ENTRY_COUNT + 1, PRNG_TOO_FEW_ENTRIES},
  {"a pool of (size_t)-1 entries", SIZE_MAX, 1, PRNG_TOO_LARGE},
  {"a pool with one entry more than can exist", MOST_NUMBERS + 1, 1, PRNG_TOO_LARGE},
  {"the same without a draw", MOST_NUMBERS + 1, 0, PRNG_TOO_LARGE},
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

  /**
   * What the call has to say.
   *
   * @var enum prng_status expected.
   */
  enum prng_status expected;
};

/**
 * The refused arrays of prng_shuffle(). The bytes of the third one wrap around to 16.
 */
static const struct refused_shuffle refused_shuffles[] = {
  {"entries without a size", ENTRY_COUNT, 0, PRNG_BAD_ARGUMENT},
  {"no entries without a size", 0, 0, PRNG_BAD_ARGUMENT},
  {"entries whose bytes don't fit into a size_t", SIZE_MAX / 8 + 3, 8, PRNG_TOO_LARGE},
  {"(size_t)-1 entries of one byte", SIZE_MAX, 1, PRNG_TOO_LARGE},
  {"one byte more than can exist", MOST_BYTES + 1, 1, PRNG_TOO_LARGE},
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

  /**
   * What the call has to say.
   *
   * @var enum prng_status expected.
   */
  enum prng_status expected;
};

/**
 * The refused weights and samples.
 */
static const struct refused_weights refused_weights[] = {
  {"a sample larger than its weighted pool", {1.0, 1.0, 1.0}, 4, PRNG_TOO_FEW_ENTRIES},
  {"a sample larger than the number of weights above 0", {1.0, 0.0, 1.0}, 3, PRNG_TOO_FEW_ENTRIES},
  {"one entry when every weight is 0", {0.0, 0.0, 0.0}, 1, PRNG_TOO_FEW_ENTRIES},
  {"a weight below 0", {1.0, 5.0, -0.5}, 1, PRNG_BAD_ARGUMENT},
  {"a weight below 0 without a draw", {1.0, 5.0, -0.5}, 0, PRNG_BAD_ARGUMENT},
  {"an infinite weight", {1.0, INFINITY, 1.0}, 1, PRNG_NOT_FINITE},
  {"a weight of minus infinity", {-INFINITY, 1.0, 1.0}, 1, PRNG_NOT_FINITE},
  {"a weight that is not a number", {1.0, 1.0, NAN}, 1, PRNG_NOT_FINITE},
  {"weights whose sum is too large for a double", {DBL_MAX, 1.0, DBL_MAX}, 1, PRNG_TOO_LARGE},
  {"weights whose sum is the first double above DBL_MAX / 2", {0x1p1022, 0.0, 0x1p1022}, 1, PRNG_TOO_LARGE},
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

  /**
   * What the call has to say.
   *
   * @var enum prng_status expected.
   */
  enum prng_status expected;
};

/**
 * Tell whether a generator is as right after SEED: another one with this seed gives the same
 * outputs.
 *
 * @param struct prng *prng
 *   The generator. The outputs are taken from it.
 *
 * @return bool
 *   true when it is.
 */
static bool is_untouched(struct prng *prng) {
  struct prng twin = prng_start(SEED);
  int different_count = 0;
  for (int i = 0; i < STATE_OUTPUTS; i++) {
    uint64_t output = prng_next(prng);
    uint64_t expected = prng_next(&twin);
    different_count += (output == expected) ? 0 : 1;
  }
  return different_count == 0;
}

/**
 * Check that a call was refused, and that the generator and the array are as they were.
 *
 * @param const char *name
 *   What was refused.
 * @param bool is_refused
 *   Whether the call said what it has to.
 * @param struct prng *prng
 *   The generator, which started with SEED. It is started again afterwards.
 * @param const size_t *entries
 *   The array, which started with the first entries.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_unchanged(const char *name, bool is_refused, struct prng *prng, const size_t *entries) {
  bool is_generator_same = is_untouched(prng);
  *prng = prng_start(SEED);
  int difference = memcmp(entries, first_entries, ENTRY_COUNT * sizeof(*entries));
  bool is_unchanged = (is_generator_same && difference == 0);
  return unit_test_report(name, "it is refused, and nothing changes", is_refused && is_unchanged);
}

/**
 * Check every refused pool of prng_sample().
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_samples(void) {
  struct prng prng = prng_start(SEED);
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(refused_samples) / sizeof(refused_samples[0]); i++) {
    const struct refused_sample *refused = &refused_samples[i];
    enum prng_status status = prng_sample(&prng, entries, refused->pool_size, refused->sample_size);
    failures += check_unchanged(refused->name, status == refused->expected, &prng, entries);
  }
  return failures;
}

/**
 * Check every refused array of prng_shuffle().
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_shuffles(void) {
  struct prng prng = prng_start(SEED);
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(refused_shuffles) / sizeof(refused_shuffles[0]); i++) {
    const struct refused_shuffle *refused = &refused_shuffles[i];
    enum prng_status status = prng_shuffle(&prng, entries, refused->count, refused->item_size);
    failures += check_unchanged(refused->name, status == refused->expected, &prng, entries);
  }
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
 * @param enum prng_status expected
 *   What the call has to say.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_refused_pool(const char *name, const struct prng_weighted_pool *pool, size_t sample_size, const size_t *entries, enum prng_status expected) {
  struct prng prng = prng_start(SEED);
  enum prng_status status = prng_sample_weighted(&prng, pool, sample_size);
  size_t failures = check_unchanged(name, status == expected, &prng, entries);
  return failures;
}

/**
 * Check every refused weight, and every refused sample.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_weights(void) {
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(refused_weights) / sizeof(refused_weights[0]); i++) {
    const struct refused_weights *refused = &refused_weights[i];
    struct prng_weighted_pool pool = {.weights = refused->weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = ENTRY_COUNT};
    failures += check_refused_pool(refused->name, &pool, refused->sample_size, entries, refused->expected);
  }
  return failures;
}

/**
 * Check weights whose sum is finite in the order of the call, and infinite in the one that a
 * draw of the sixth entry leaves.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_order_of_large_weights(void) {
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
  size_t failures = unit_test_report("the large weights", "only another order gives an infinite sum", sum == DBL_MAX && next_sum > DBL_MAX);
  struct prng_weighted_pool pool = {.weights = weights, .weight_count = 7, .entries = entries, .entry_count = 7};
  return failures + check_refused_pool("weights whose sum is infinite in another order", &pool, 2, entries, PRNG_TOO_LARGE);
}

/**
 * Check every pool without an array, or with a wrong count. No entry is drawn, so the pool
 * alone is what the call refuses.
 *
 * The last pool is refused without its check too, because what stands behind the entries is
 * hardly ever an index. Only AddressSanitizer sees then that it was read.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_pools(void) {
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  const struct refused_pool refused_pools[] = {
    {"a pool without weights", {.weights = NULL, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = ENTRY_COUNT}, PRNG_BAD_ARGUMENT},
    {"a pool without entries", {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = NULL, .entry_count = ENTRY_COUNT}, PRNG_BAD_ARGUMENT},
    {"an empty pool without weights", {.weights = NULL, .weight_count = 0, .entries = entries, .entry_count = 0}, PRNG_BAD_ARGUMENT},
    {"an empty pool without an array of entries", {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = NULL, .entry_count = 0}, PRNG_BAD_ARGUMENT},
    {"a last entry that is equal to the number of weights", {.weights = good_weights, .weight_count = ENTRY_COUNT - 1, .entries = entries, .entry_count = ENTRY_COUNT}, PRNG_BAD_ARGUMENT},
    {"one weight more than can exist", {.weights = good_weights, .weight_count = MOST_NUMBERS + 1, .entries = entries, .entry_count = ENTRY_COUNT}, PRNG_TOO_LARGE},
    {"one entry more than can exist", {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = MOST_NUMBERS + 1}, PRNG_TOO_LARGE},
  };
  size_t failures = check_refused_pool("no pool", NULL, 0, entries, PRNG_BAD_ARGUMENT);
  for (size_t i = 0; i < sizeof(refused_pools) / sizeof(refused_pools[0]); i++) {
    failures += check_refused_pool(refused_pools[i].name, &refused_pools[i].pool, 0, entries, refused_pools[i].expected);
  }
  return failures;
}

/**
 * Check that the largest arrays that can exist are accepted. Nobody has one, so the calls
 * draw nothing, and touch nothing.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_largest_pool(void) {
  struct prng prng = prng_start(SEED);
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  enum prng_status status = prng_sample(&prng, entries, MOST_NUMBERS, 0);
  return unit_test_report("prng_sample()", "it accepts the largest pool that can exist", status == PRNG_OK);
}

/**
 * Check the calls that change an array, without a generator that gives numbers.
 *
 * @param struct prng *prng
 *   NULL, or a generator that nobody started.
 * @param const char *name
 *   What the test is for.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_status_without_generator(struct prng *prng, const char *name) {
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  struct prng_weighted_pool pool = {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = ENTRY_COUNT};
  enum prng_status status = prng_sample(prng, entries, ENTRY_COUNT, 1);
  size_t failures = unit_test_report("prng_sample()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_sample_weighted(prng, &pool, 1);
  failures += unit_test_report("prng_sample_weighted()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_shuffle(prng, entries, ENTRY_COUNT, sizeof(*entries));
  failures += unit_test_report("prng_shuffle()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_shuffle_sizes(prng, entries, ENTRY_COUNT);
  failures += unit_test_report("prng_shuffle_sizes()", name, status == PRNG_BAD_ARGUMENT);
  double values[ENTRY_COUNT] = {0.0, 1.0, 2.0};
  status = prng_shuffle_doubles(prng, values, ENTRY_COUNT);
  failures += unit_test_report("prng_shuffle_doubles()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_sample_places(prng, ENTRY_COUNT, entries, 1);
  failures += unit_test_report("prng_sample_places()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_sample_weighted_places(prng, good_weights, ENTRY_COUNT, entries, 1);
  failures += unit_test_report("prng_sample_weighted_places()", name, status == PRNG_BAD_ARGUMENT);
  int difference = memcmp(entries, first_entries, sizeof(entries));
  return failures + unit_test_report("the entries stay", name, difference == 0);
}

/**
 * Check that a missing generator is refused also where there is nothing to draw.
 *
 * @param struct prng *prng
 *   NULL, or a generator that nobody started.
 * @param const char *name
 *   What the test is for.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_nothing_without_generator(struct prng *prng, const char *name) {
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  struct prng_weighted_pool pool = {.weights = good_weights, .weight_count = ENTRY_COUNT, .entries = entries, .entry_count = 0};
  enum prng_status status = prng_sample(prng, entries, 0, 0);
  size_t failures = unit_test_report("prng_sample()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_sample_weighted(prng, &pool, 0);
  failures += unit_test_report("prng_sample_weighted()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_sample_places(prng, 0, entries, 0);
  failures += unit_test_report("prng_sample_places()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_sample_weighted_places(prng, good_weights, 0, entries, 0);
  failures += unit_test_report("prng_sample_weighted_places()", name, status == PRNG_BAD_ARGUMENT);
  status = prng_shuffle(prng, entries, 0, sizeof(*entries));
  return failures + unit_test_report("prng_shuffle()", name, status == PRNG_BAD_ARGUMENT);
}

/**
 * Check the calls that give a number, without a generator that has one.
 *
 * @param struct prng *prng
 *   NULL, or a generator that nobody started.
 * @param const char *name
 *   What the test is for.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_number_without_generator(struct prng *prng, const char *name) {
  uint64_t output = prng_next(prng);
  size_t failures = unit_test_report("prng_next()", name, output == 0);
  double number = prng_next_double(prng);
  bool is_missing = isnan(number);
  failures += unit_test_report("prng_next_double()", name, is_missing);
  number = prng_uniform(prng);
  is_missing = isnan(number);
  failures += unit_test_report("prng_uniform()", name, is_missing);
  uint64_t drawn = prng_next_below(prng, 6);
  uint64_t only_draw = prng_next_below(prng, 1);
  return failures + unit_test_report("prng_next_below()", name, drawn == PRNG_NO_NUMBER && only_draw == PRNG_NO_NUMBER);
}

/**
 * Check that a generator is a started one as soon as a single word of it isn't 0, whichever it is.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_single_words(void) {
  int refused_count = 0;
  for (size_t i = 0; i < PRNG_STATE_WORDS; i++) {
    struct prng prng = {.state = {0}};
    prng.state[i] = 1;
    uint64_t number = prng_next_below(&prng, 10);
    refused_count += (number < 10) ? 0 : 1;
  }
  return unit_test_report("prng_next_below()", "one word that isn't 0 is enough for a generator", refused_count == 0);
}

/**
 * Check a sample and a shuffle without an array.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_missing_array(void) {
  struct prng prng = prng_start(SEED);
  enum prng_status status = prng_sample(&prng, NULL, ENTRY_COUNT, 1);
  size_t failures = check_unchanged("a sample without a pool", status == PRNG_BAD_ARGUMENT, &prng, first_entries);
  status = prng_sample(&prng, NULL, 0, 0);
  failures += check_unchanged("a sample of no entries without a pool", status == PRNG_BAD_ARGUMENT, &prng, first_entries);
  status = prng_shuffle(&prng, NULL, ENTRY_COUNT, sizeof(size_t));
  failures += check_unchanged("a shuffle without an array", status == PRNG_BAD_ARGUMENT, &prng, first_entries);
  status = prng_shuffle(&prng, NULL, 0, sizeof(size_t));
  failures += check_unchanged("a shuffle of no entries without an array", status == PRNG_BAD_ARGUMENT, &prng, first_entries);
  return failures;
}

/**
 * Check the shuffles that know the type of an entry: without an array, and with too many entries.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_typed_shuffles(void) {
  struct prng prng = prng_start(SEED);
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  enum prng_status status = prng_shuffle_sizes(&prng, NULL, ENTRY_COUNT);
  size_t failures = check_unchanged("a shuffle of sizes without an array", status == PRNG_BAD_ARGUMENT, &prng, entries);
  status = prng_shuffle_sizes(&prng, entries, MOST_NUMBERS + 1);
  failures += check_unchanged("one size more than can exist", status == PRNG_TOO_LARGE, &prng, entries);
  status = prng_shuffle_doubles(&prng, NULL, ENTRY_COUNT);
  failures += check_unchanged("a shuffle of doubles without an array", status == PRNG_BAD_ARGUMENT, &prng, entries);
  double value = 1.0;
  status = prng_shuffle_doubles(&prng, &value, MOST_NUMBERS + 1);
  return failures + check_unchanged("one double more than can exist", status == PRNG_TOO_LARGE && value == 1.0, &prng, entries);
}

/**
 * Check the samples that need no pool: without an array, with a sample that is too large, and with
 * more places than an array can have.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_places(void) {
  struct prng prng = prng_start(SEED);
  size_t places[ENTRY_COUNT];
  memcpy(places, first_entries, sizeof(places));
  enum prng_status status = prng_sample_places(&prng, ENTRY_COUNT, NULL, 1);
  size_t failures = check_unchanged("places without an array for them", status == PRNG_BAD_ARGUMENT, &prng, places);
  status = prng_sample_places(&prng, ENTRY_COUNT - 1, places, ENTRY_COUNT);
  failures += check_unchanged("more places than there are", status == PRNG_TOO_FEW_ENTRIES, &prng, places);
  status = prng_sample_places(&prng, MOST_BYTES + 1, places, 1);
  failures += check_unchanged("one place more than an array can have", status == PRNG_TOO_LARGE, &prng, places);
  status = prng_sample_places(&prng, SIZE_MAX, places, 1);
  failures += check_unchanged("a number of places that went below 0", status == PRNG_TOO_LARGE, &prng, places);
  status = prng_sample_places(&prng, SIZE_MAX, places, 0);
  failures += check_unchanged("the same number without a draw", status == PRNG_TOO_LARGE, &prng, places);
  status = prng_sample_weighted_places(&prng, good_weights, ENTRY_COUNT, NULL, 1);
  failures += check_unchanged("places by weight without an array for them", status == PRNG_BAD_ARGUMENT, &prng, places);
  status = prng_sample_weighted_places(&prng, NULL, ENTRY_COUNT, places, 1);
  failures += check_unchanged("places without weights", status == PRNG_BAD_ARGUMENT, &prng, places);
  status = prng_sample_weighted_places(&prng, good_weights, MOST_NUMBERS + 1, places, 1);
  return failures + check_unchanged("places with one weight more than can exist", status == PRNG_TOO_LARGE, &prng, places);
}

/**
 * Check every refused weight, and every refused sample, without a pool.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_weights_of_places(void) {
  struct prng prng = prng_start(SEED);
  size_t places[ENTRY_COUNT];
  memcpy(places, first_entries, sizeof(places));
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(refused_weights) / sizeof(refused_weights[0]); i++) {
    const struct refused_weights *refused = &refused_weights[i];
    enum prng_status status = prng_sample_weighted_places(&prng, refused->weights, ENTRY_COUNT, places, refused->sample_size);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "places with %s", refused->name);
    failures += check_unchanged(name, status == refused->expected, &prng, places);
  }
  return failures;
}

/**
 * Check a draw below 0.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_limit_zero(void) {
  struct prng prng = prng_start(SEED);
  uint64_t drawn = prng_next_below(&prng, 0);
  size_t failures = check_unchanged("a draw below 0", drawn == PRNG_NO_NUMBER, &prng, first_entries);
  return failures;
}

/** {@inheritdoc} */
size_t run_refusal_unit_tests(void) {
  size_t failures = check_refused_samples();
  failures += check_refused_shuffles();
  failures += check_refused_pools();
  failures += check_refused_weights();
  failures += check_order_of_large_weights();
  failures += check_largest_pool();
  failures += check_status_without_generator(NULL, "without a generator");
  failures += check_nothing_without_generator(NULL, "no entries without a generator");
  failures += check_number_without_generator(NULL, "no number without a generator");
  struct prng nobody = {.state = {0}};
  failures += check_status_without_generator(&nobody, "a generator that nobody started");
  failures += check_nothing_without_generator(&nobody, "no entries, and a generator that nobody started");
  failures += check_number_without_generator(&nobody, "no number from a generator that nobody started");
  failures += check_single_words();
  failures += check_missing_array();
  failures += check_refused_typed_shuffles();
  failures += check_refused_places();
  failures += check_refused_weights_of_places();
  failures += check_limit_zero();
  return failures;
}
