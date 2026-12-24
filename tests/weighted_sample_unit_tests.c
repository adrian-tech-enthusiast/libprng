/**
 * @file weighted_sample_unit_tests.c
 * @brief The unit tests of prng_sample_weighted().
 *
 * The known samples come from a second program, written in Python from the
 * published algorithms alone.
 */

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/prng.h"
#include "weighted_sample_unit_tests.h"

/**
 * What each line of these tests names.
 */
#define SUBJECT "prng_sample_weighted()"

/**
 * The most entries a pool has here.
 */
#define LARGEST_POOL 10

/**
 * The entries of the frequency check, with the weights 1 to 4, and its samples.
 */
#define PAIR_POOL_SIZE 4
#define PAIR_SAMPLE_COUNT 1000000

/**
 * The entries of the check with the weights of 0, and its samples.
 */
#define ZERO_POOL_SIZE 5
#define ZERO_SAMPLE_COUNT 1000000

/**
 * The entries of the calls that are refused, and their weights.
 */
#define REFUSED_POOL_SIZE 3
#define REFUSED_WEIGHT_COUNT 4

/**
 * The weights from 1 to 4.
 */
static const double small_weights[] = {1.0, 2.0, 3.0, 4.0};

/**
 * Ten weights, one of them 0. Most of them aren't exact in a double.
 */
static const double mixed_weights[] = {1.0 / 3.0, 0.1, 0.2, 0.7, 1.0 / 7.0, 2.5, 1e-3, 0.0, 11.0, 0.9};

/**
 * Weights from the largest to the smallest numbers of a double.
 */
static const double distant_weights[] = {1e300, 1.0, 1e-300, DBL_TRUE_MIN};

/**
 * Weights whose sum is close to the largest double.
 */
static const double large_weights[] = {8e307, 4e307, 2e307};

/**
 * Weights where the second one is below 0.
 */
static const double partly_wrong_weights[] = {1.0, -1.0, 2.0, 3.0};

/**
 * One sample that a second program worked out.
 */
struct known_weighted_sample {
  /**
   * What the case is, for the pass or fail line.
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
   * The number of entries in the pool.
   *
   * @var size_t pool_size.
   */
  size_t pool_size;

  /**
   * The number of entries to draw.
   *
   * @var size_t sample_size.
   */
  size_t sample_size;

  /**
   * The pool before the call.
   *
   * @var size_t pool[LARGEST_POOL].
   */
  size_t pool[LARGEST_POOL];

  /**
   * The pool after it: the sample, and the rest behind it.
   *
   * @var size_t expected[LARGEST_POOL].
   */
  size_t expected[LARGEST_POOL];

  /**
   * The generator's next output after the sample: it shows how many outputs the
   * sample used.
   *
   * @var uint64_t next_output.
   */
  uint64_t next_output;
};

/**
 * The known samples.
 */
static const struct known_weighted_sample known_samples[] = {
  {"2 of 4 with seed 0", 0, small_weights, 4, 2, {0, 1, 2, 3}, {3, 2, 1, 0}, UINT64_C(0x1a5f849d4933e6e0)},
  {"2 of 4 with seed 42", 42, small_weights, 4, 2, {0, 1, 2, 3}, {0, 2, 1, 3}, UINT64_C(0xae17533239e499a1)},
  {"all 4 with seed 42", 42, small_weights, 4, 4, {0, 1, 2, 3}, {0, 2, 3, 1}, UINT64_C(0xfde6dc7fe2ec5e64)},
  {"4 of 10", 12345, mixed_weights, 10, 4, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {8, 3, 9, 4, 1, 5, 6, 7, 0, 2}, UINT64_C(0x8e2076aeed51c648)},
  {"all 9 of 10 that have a weight", 7, mixed_weights, 10, 9, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {8, 5, 9, 2, 3, 4, 0, 1, 6, 7}, UINT64_C(0x26dd6ba0018e0163)},
  {"2 of the entries 9, 3 and 5", 1, mixed_weights, 3, 2, {9, 3, 5}, {5, 9, 3}, UINT64_C(0x92f89756082a4514)},
  {"2 of the entries 0, 2 and 3, when the weight of 1 is below 0", 0, partly_wrong_weights, 3, 2, {0, 2, 3}, {3, 0, 2}, UINT64_C(0x1a5f849d4933e6e0)},
  {"weights from 1e300 to the smallest double", 3, distant_weights, 4, 4, {0, 1, 2, 3}, {0, 1, 2, 3}, UINT64_C(0x6cb24c8fb224980a)},
  {"weights whose sum is close to the largest double", 5, large_weights, 3, 3, {0, 1, 2}, {0, 1, 2}, UINT64_C(0xd2511e20de933bc5)},
  {"none of 4", 42, small_weights, 4, 0, {0, 1, 2, 3}, {0, 1, 2, 3}, UINT64_C(0x15780b2e0c2ec716)},
  {"none of an empty pool", 42, small_weights, 0, 0, {0}, {0}, UINT64_C(0x15780b2e0c2ec716)}
};

/**
 * One call that is refused.
 */
struct refused_call {
  /**
   * What is refused, for the pass or fail line.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The weights.
   *
   * @var double weights[REFUSED_WEIGHT_COUNT].
   */
  double weights[REFUSED_WEIGHT_COUNT];

  /**
   * The pool.
   *
   * @var size_t pool[REFUSED_POOL_SIZE].
   */
  size_t pool[REFUSED_POOL_SIZE];

  /**
   * The number of entries to draw.
   *
   * @var size_t sample_size.
   */
  size_t sample_size;
};

/**
 * The calls that are refused because of their weights or their sample.
 */
static const struct refused_call refused_calls[] = {
  {"more entries than the pool has", {1.0, 1.0, 1.0, 1.0}, {0, 1, 2}, 4},
  {"more entries than have a weight above 0", {1.0, 0.0, 1.0, 1.0}, {0, 1, 2}, 3},
  {"one entry when every weight is 0", {0.0, 0.0, 0.0, 1.0}, {0, 1, 2}, 1},
  {"a weight below 0", {1.0, 5.0, -0.5, 1.0}, {0, 1, 2}, 1},
  {"a weight below 0 when none is drawn", {1.0, 5.0, -0.5, 1.0}, {0, 1, 2}, 0},
  {"an infinite weight", {1.0, INFINITY, 1.0, 1.0}, {0, 1, 2}, 1},
  {"a weight of minus infinity", {-INFINITY, 1.0, 1.0, 1.0}, {0, 1, 2}, 1},
  {"a weight that is not a number", {1.0, 1.0, NAN, 1.0}, {0, 1, 2}, 1},
  {"weights whose sum is too large for a double", {DBL_MAX, 1.0, DBL_MAX, 1.0}, {0, 1, 2}, 1},
  {"a weight below 0 that isn't among the first three", {1.0, 2.0, 3.0, -1.0}, {0, 1, 3}, 1}
};

/**
 * Tell whether two pools hold the same entries in the same order.
 *
 * @param const size_t *pool
 *   One pool.
 * @param const size_t *expected
 *   The other one.
 * @param size_t pool_size
 *   The number of entries in each.
 *
 * @return int
 *   1 when they do, otherwise 0.
 */
static int is_same_pool(const size_t *pool, const size_t *expected, size_t pool_size) {
  for (size_t i = 0; i < pool_size; i++) {
    if (pool[i] != expected[i]) {
      return 0;
    }
  }
  return 1;
}

/**
 * Check one known sample, the rest of its pool, and the generator's next output.
 *
 * @param const struct known_weighted_sample *known
 *   The sample.
 *
 * @return int
 *   0 when all of it is right, otherwise 1.
 */
static int check_known_sample(const struct known_weighted_sample *known) {
  struct prng prng;
  prng_seed(&prng, known->seed);
  size_t pool[LARGEST_POOL];
  memcpy(pool, known->pool, sizeof(pool));
  const int status = prng_sample_weighted(&prng, known->weights, pool, known->pool_size, known->sample_size);
  const uint64_t next_output = prng_next(&prng);
  const int is_right_pool = is_same_pool(pool, known->expected, known->pool_size);
  const int is_right = (status == 0 && next_output == known->next_output && is_right_pool == 1);
  return unit_test_report(SUBJECT, is_right, known->name);
}

/**
 * Check how often each ordered pair of 2 out of 4 comes up.
 *
 * With the weights 1 to 4, whose sum is 10, the pair of a and b has the chance
 * a / 10 * b / (10 - a). Its count has the variance n * p * (1 - p), and must be
 * within five standard deviations. The check compares the squares, so it needs no
 * square root.
 *
 * @return int
 *   0 when every count is, otherwise 1.
 */
static int check_pairs(void) {
  struct prng prng;
  prng_seed(&prng, 2);
  long counts[PAIR_POOL_SIZE][PAIR_POOL_SIZE] = {{0}};
  int is_right = 1;
  for (long i = 0; i < PAIR_SAMPLE_COUNT; i++) {
    size_t pool[PAIR_POOL_SIZE] = {0, 1, 2, 3};
    const int status = prng_sample_weighted(&prng, small_weights, pool, PAIR_POOL_SIZE, 2);
    if (status != 0) {
      is_right = 0;
    }
    counts[pool[0]][pool[1]]++;
  }
  for (int first = 0; first < PAIR_POOL_SIZE; first++) {
    for (int second = 0; second < PAIR_POOL_SIZE; second++) {
      const double first_weight = small_weights[first];
      const double pair_chance = first_weight / 10.0 * small_weights[second] / (10.0 - first_weight);
      // An entry never comes twice in one sample.
      const double chance = (first == second) ? 0.0 : pair_chance;
      const double wanted = PAIR_SAMPLE_COUNT * chance;
      const double largest_square = 5.0 * 5.0 * wanted * (1.0 - chance);
      const double distance = (double)counts[first][second] - wanted;
      if (distance * distance > largest_square) {
        printf("The pair %d, %d came up %ld times.\n", first, second, counts[first][second]);
        is_right = 0;
      }
    }
  }
  return unit_test_report(SUBJECT, is_right, "each of the 12 ordered pairs comes up by its weights");
}

/**
 * Check that an entry of weight 0 never comes up: at the start, in the middle and at
 * the end of the pool.
 *
 * @return int
 *   0 when none did, otherwise 1.
 */
static int check_weights_of_zero(void) {
  const double weights[ZERO_POOL_SIZE] = {0.0, 1.0, 0.0, 1.0, 0.0};
  struct prng prng;
  prng_seed(&prng, 11);
  int is_right = 1;
  for (long i = 0; i < ZERO_SAMPLE_COUNT; i++) {
    size_t pool[ZERO_POOL_SIZE] = {0, 1, 2, 3, 4};
    const int status = prng_sample_weighted(&prng, weights, pool, ZERO_POOL_SIZE, 2);
    // The entries 1 and 3, in one order or the other.
    if (status != 0 || pool[0] + pool[1] != 4 || pool[0] % 2 != 1) {
      is_right = 0;
    }
  }
  return unit_test_report(SUBJECT, is_right, "an entry of weight 0 never comes up");
}

/**
 * Check the only case in which rounding leaves the search without a result: a number
 * above 0.5 times the smallest double is that double again, so no sum is greater.
 * The entry with this weight is the right one, and not the last one.
 *
 * @return int
 *   0 when it comes up each time, otherwise 1.
 */
static int check_smallest_weight(void) {
  const double weights[REFUSED_POOL_SIZE] = {0.0, DBL_TRUE_MIN, 0.0};
  struct prng prng;
  prng_seed(&prng, 13);
  int is_right = 1;
  for (int i = 0; i < 100; i++) {
    size_t pool[REFUSED_POOL_SIZE] = {0, 1, 2};
    const int status = prng_sample_weighted(&prng, weights, pool, REFUSED_POOL_SIZE, 1);
    if (status != 0 || pool[0] != 1) {
      is_right = 0;
    }
  }
  return unit_test_report(SUBJECT, is_right, "the smallest weight of all is found");
}

/**
 * Check that three calls for one entry each give the same as one call for three.
 *
 * @return int
 *   0 when both pools and both generators are the same, otherwise 1.
 */
static int check_single_calls(void) {
  struct prng at_once;
  struct prng one_by_one;
  prng_seed(&at_once, 17);
  prng_seed(&one_by_one, 17);
  size_t pool[LARGEST_POOL] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  size_t same_pool[LARGEST_POOL] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  int status = prng_sample_weighted(&at_once, mixed_weights, pool, LARGEST_POOL, 3);
  for (size_t i = 0; i < 3; i++) {
    status += prng_sample_weighted(&one_by_one, mixed_weights, same_pool + i, LARGEST_POOL - i, 1);
  }
  const uint64_t output = prng_next(&at_once);
  const uint64_t same_output = prng_next(&one_by_one);
  const int is_same = is_same_pool(pool, same_pool, LARGEST_POOL);
  const int is_right = (status == 0 && is_same == 1 && output == same_output);
  return unit_test_report(SUBJECT, is_right, "one call for 3 entries gives the same as 3 calls for one");
}

/**
 * Check one refused call: it must return 1, and leave the pool and the generator as
 * they were.
 *
 * @param const struct refused_call *call
 *   The call.
 *
 * @return int
 *   0 when it was refused, otherwise 1.
 */
static int check_refused(const struct refused_call *call) {
  struct prng prng;
  struct prng untouched;
  prng_seed(&prng, 3);
  prng_seed(&untouched, 3);
  size_t pool[REFUSED_POOL_SIZE];
  memcpy(pool, call->pool, sizeof(pool));
  const int status = prng_sample_weighted(&prng, call->weights, pool, REFUSED_POOL_SIZE, call->sample_size);
  const uint64_t output = prng_next(&prng);
  const uint64_t expected_output = prng_next(&untouched);
  const int is_same = is_same_pool(pool, call->pool, REFUSED_POOL_SIZE);
  const int is_right = (status == 1 && is_same == 1 && output == expected_output);
  return unit_test_report(SUBJECT, is_right, call->name);
}

/**
 * Check the calls without a generator, without weights and without a pool.
 *
 * @return int
 *   0 when each was refused, otherwise 1.
 */
static int check_missing_arguments(void) {
  struct prng prng;
  struct prng untouched;
  prng_seed(&prng, 3);
  prng_seed(&untouched, 3);
  size_t pool[PAIR_POOL_SIZE] = {0, 1, 2, 3};
  const size_t same_pool[PAIR_POOL_SIZE] = {0, 1, 2, 3};
  int refused_count = prng_sample_weighted(NULL, small_weights, pool, PAIR_POOL_SIZE, 1);
  refused_count += prng_sample_weighted(&prng, NULL, pool, PAIR_POOL_SIZE, 1);
  refused_count += prng_sample_weighted(&prng, small_weights, NULL, PAIR_POOL_SIZE, 1);
  const uint64_t output = prng_next(&prng);
  const uint64_t expected_output = prng_next(&untouched);
  const int is_same = is_same_pool(pool, same_pool, PAIR_POOL_SIZE);
  const int is_right = (refused_count == 3 && is_same == 1 && output == expected_output);
  return unit_test_report(SUBJECT, is_right, "no generator, no weights and no pool are refused");
}

/** {@inheritdoc} */
int run_weighted_sample_unit_tests(void) {
  // Run every check; one failure does not hide the ones after it.
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_samples) / sizeof(known_samples[0]); i++) {
    failures += check_known_sample(&known_samples[i]);
  }
  failures += check_pairs();
  failures += check_weights_of_zero();
  failures += check_smallest_weight();
  failures += check_single_calls();
  for (size_t i = 0; i < sizeof(refused_calls) / sizeof(refused_calls[0]); i++) {
    failures += check_refused(&refused_calls[i]);
  }
  failures += check_missing_arguments();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
