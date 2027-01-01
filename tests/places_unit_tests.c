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
 * @file places_unit_tests.c
 * @brief The unit tests of the samples that need no pool.
 *
 * The other tests hold the samples of a pool against known ones. So these here compare the places
 * with such a sample.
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
#include "next_output.h"
#include "places_unit_tests.h"

/**
 * The most places here.
 */
#define LARGEST_COUNT 60

/**
 * The number of weights of a case at an edge.
 */
#define EDGE_COUNT 3

/**
 * What stands in an array before a call.
 */
#define UNTOUCHED_PLACE 777

/**
 * How many arrays of weights are drawn.
 */
#define WEIGHT_ROUNDS 5000

/**
 * The size of a sample out of all places that a size_t can count.
 */
#define FAR_SAMPLE 3

/**
 * Tell whether an array holds a sample, and nothing new behind it.
 *
 * @param const size_t *places
 *   The array, with LARGEST_COUNT entries.
 * @param const size_t *expected
 *   The sample.
 * @param size_t sample_size
 *   The size of the sample.
 *
 * @return bool
 *   true when it does.
 */
static bool has_sample(const size_t *places, const size_t *expected, size_t sample_size) {
  for (size_t i = 0; i < LARGEST_COUNT; i++) {
    size_t expected_place = (i < sample_size) ? expected[i] : UNTOUCHED_PLACE;
    if (places[i] != expected_place) {
      return false;
    }
  }
  return true;
}

/**
 * Fill an array with what no call writes.
 *
 * @param size_t *places_out
 *   Receives LARGEST_COUNT entries.
 */
static void clear_places(size_t *places_out) {
  for (size_t i = 0; i < LARGEST_COUNT; i++) {
    places_out[i] = UNTOUCHED_PLACE;
  }
}

/**
 * Compare the places with the sample of a pool, for each sample of up to 60 places.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_every_size(void) {
  int wrong_count = 0;
  for (size_t place_count = 0; place_count <= LARGEST_COUNT; place_count++) {
    for (size_t sample_size = 0; sample_size <= place_count; sample_size++) {
      size_t pool[LARGEST_COUNT];
      fill_entries(pool, LARGEST_COUNT);
      struct prng twin = prng_start(place_count * (LARGEST_COUNT + 1) + sample_size);
      struct prng prng = twin;
      enum prng_status pool_status = prng_sample(&twin, pool, place_count, sample_size);
      size_t places[LARGEST_COUNT];
      clear_places(places);
      enum prng_status status = prng_sample_places(&prng, place_count, places, sample_size);
      bool is_same = has_sample(places, pool, sample_size);
      uint64_t expected_output = prng_next(&twin);
      uint64_t output = prng_next(&prng);
      bool are_ready = (pool_status == PRNG_OK && status == PRNG_OK);
      wrong_count += (are_ready && is_same && output == expected_output) ? 0 : 1;
    }
  }
  return unit_test_report("prng_sample_places()", wrong_count == 0, "each sample of up to 60 places is the one of a pool");
}

/**
 * Draw places out of more than any pool could hold. A second program gave the expected ones, from
 * the formula in prng.h.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_far_places(void) {
  static const uint64_t expected[FAR_SAMPLE] = {UINT64_C(0x15780b2e0c2ec716), UINT64_C(0x6104d9866d113a7f), UINT64_C(0xae17533239e499a3)};
  struct prng prng = prng_start(42);
  size_t places[FAR_SAMPLE];
  enum prng_status status = prng_sample_places(&prng, SIZE_MAX, places, FAR_SAMPLE);
  int wrong_count = 0;
  for (size_t i = 0; i < FAR_SAMPLE; i++) {
    wrong_count += (places[i] == expected[i]) ? 0 : 1;
  }
  return unit_test_report("prng_sample_places()", status == PRNG_OK && wrong_count == 0, "3 of SIZE_MAX places");
}

/**
 * Draw weights: about a third of them is 0, and some have the same size.
 *
 * @param struct prng *prng
 *   The generator.
 * @param double *weights_out
 *   Receives LARGEST_COUNT weights.
 */
static void draw_weights(struct prng *prng, double *weights_out) {
  uint64_t kind = prng_next_below(prng, 3);
  for (size_t i = 0; i < LARGEST_COUNT; i++) {
    double number = prng_next_double(prng);
    uint64_t small_number = prng_next_below(prng, 3);
    double small = (double)small_number;
    weights_out[i] = (kind == 0) ? number : small;
  }
}

/**
 * Compare the places with the sample by weight of a pool, for many weights and sizes. A sample that
 * is too large for its weights has to be refused by both.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_weights(void) {
  struct prng source = prng_start(7);
  int wrong_count = 0;
  int refused_count = 0;
  for (int round = 0; round < WEIGHT_ROUNDS; round++) {
    double weights[LARGEST_COUNT];
    draw_weights(&source, weights);
    size_t weight_count = (size_t)prng_next_below(&source, LARGEST_COUNT + 1);
    size_t sample_size = (size_t)prng_next_below(&source, weight_count + 1);
    size_t entries[LARGEST_COUNT];
    fill_entries(entries, LARGEST_COUNT);
    const struct prng_weighted_pool pool = {.weights = weights, .weight_count = weight_count, .entries = entries, .entry_count = weight_count};
    struct prng twin = source;
    struct prng prng = source;
    enum prng_status pool_status = prng_sample_weighted(&twin, &pool, sample_size);
    size_t places[LARGEST_COUNT];
    clear_places(places);
    enum prng_status status = prng_sample_weighted_places(&prng, weights, weight_count, places, sample_size);
    size_t written_count = (status == PRNG_OK) ? sample_size : 0;
    bool is_same = has_sample(places, entries, written_count);
    int state_difference = memcmp(&prng, &twin, sizeof(prng));
    wrong_count += (status == pool_status && is_same && state_difference == 0) ? 0 : 1;
    refused_count += (status == PRNG_TOO_FEW_ENTRIES) ? 1 : 0;
  }
  int failures = unit_test_report("prng_sample_weighted_places()", wrong_count == 0, "5,000 samples are those of a pool");
  return failures + unit_test_report("the weights of the tests", refused_count > WEIGHT_ROUNDS / 10 && refused_count < WEIGHT_ROUNDS / 2, "some samples are too large for them, and most aren't");
}

/**
 * Two or three weights, and an output of the generator that is at an edge of the draw.
 */
struct edge_case {

  /**
   * What the case is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The weights.
   *
   * @var double weights[EDGE_COUNT].
   */
  double weights[EDGE_COUNT];

  /**
   * The next output of the generator. Its upper 53 bits give the part of the sum.
   *
   * @var uint64_t output.
   */
  uint64_t output;

  /**
   * The place that has to be drawn.
   *
   * @var size_t expected.
   */
  size_t expected;
};

/**
 * The cases. In the last one, the largest part of the sum is rounded up to the whole sum, so no
 * place is behind it.
 */
static const struct edge_case edge_cases[] = {
  {"the smallest number, and a weight of 0 at the front", {0.0, 1.0, 2.0}, 0, 1},
  {"a number right at the end of the first weight", {1.0, 1.0, 0.0}, UINT64_C(1) << 63, 1},
  {"the largest number, and a sum that has only one bit", {0.0, DBL_TRUE_MIN, 0.0}, UINT64_MAX, 1},
};

/**
 * Draw one place in each of the cases.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_edges(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(edge_cases) / sizeof(edge_cases[0]); i++) {
    struct prng prng;
    set_next_output(&prng, edge_cases[i].output);
    size_t place = UNTOUCHED_PLACE;
    enum prng_status status = prng_sample_weighted_places(&prng, edge_cases[i].weights, EDGE_COUNT, &place, 1);
    failures += unit_test_report("prng_sample_weighted_places()", status == PRNG_OK && place == edge_cases[i].expected, edge_cases[i].name);
  }
  return failures;
}

/** {@inheritdoc} */
int run_places_unit_tests(void) {
  int failures = check_every_size();
  failures += check_far_places();
  failures += check_weights();
  failures += check_edges();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
