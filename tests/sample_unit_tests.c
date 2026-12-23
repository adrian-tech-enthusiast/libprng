/**
 * @file sample_unit_tests.c
 * @brief The unit tests of prng_sample().
 *
 * The known samples come from a second program, written in Python from the
 * published algorithms alone.
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/prng.h"
#include "sample_unit_tests.h"

/**
 * The most numbers a pool has here, and the most a known sample has.
 */
#define LARGEST_POOL 1000
#define LARGEST_KNOWN_SAMPLE 10

/**
 * What the pools in the test of the refused calls hold.
 */
#define REFUSED_POOL_SIZE 3

/**
 * The samples of the frequency check: 2 out of 5 numbers, so 20 ordered pairs.
 */
#define PAIR_POOL_SIZE 5
#define PAIR_COUNT 20
#define PAIR_SAMPLE_COUNT 1000000

/**
 * One sample that a second program worked out.
 */
struct known_sample {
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
   * The size of the pool, which holds the numbers from 0 on.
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
   * The sample, in the order in which it was drawn.
   *
   * @var size_t sample[LARGEST_KNOWN_SAMPLE].
   */
  size_t sample[LARGEST_KNOWN_SAMPLE];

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
static const struct known_sample known_samples[] = {
  {"5 of 52 with seed 0", 0, 52, 5, {44, 9, 20, 2, 13}, UINT64_C(0xffef8375d9ebcaca)},
  {"5 of 52 with seed 42", 42, 52, 5, {2, 49, 11, 28, 8}, UINT64_C(0xc50da53101795238)},
  {"all 10 with seed 42", 42, 10, 10, {2, 1, 3, 7, 8, 9, 4, 0, 6, 5}, UINT64_C(0x9556615f775fbc3d)},
  {"8 of 1000 with seed 12345", 12345, 1000, 8, {483, 617, 684, 819, 356, 81, 33, 467}, UINT64_C(0x62cea6a22cf0bd36)},
  {"the only one", 7, 1, 1, {0}, UINT64_C(0xb358faf74ef9765a)},
  {"none of 5", 42, 5, 0, {0}, UINT64_C(0x15780b2e0c2ec716)}
};

/**
 * Fill a pool with the numbers from 0 on.
 *
 * @param size_t *pool
 *   The pool.
 * @param size_t pool_size
 *   The number of its entries.
 */
static void fill_pool(size_t *pool, size_t pool_size) {
  for (size_t i = 0; i < pool_size; i++) {
    pool[i] = i;
  }
}

/**
 * Print the result of one check.
 *
 * @param int is_right
 *   1 when the check passed, otherwise 0.
 * @param const char *name
 *   What the check is.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int report(int is_right, const char *name) {
  const char *result = (is_right == 1) ? "PASS" : "FAIL";
  printf("%s: prng_sample, %s\n", result, name);
  return (is_right == 1) ? 0 : 1;
}

/**
 * Check one known sample, and the generator's next output after it.
 *
 * @param const struct known_sample *known
 *   The sample.
 *
 * @return int
 *   0 when the sample is right, otherwise 1.
 */
static int check_known_sample(const struct known_sample *known) {
  struct prng *prng = prng_create(known->seed);
  if (prng == NULL) {
    return report(0, "a generator could not be created");
  }
  size_t pool[LARGEST_POOL];
  fill_pool(pool, known->pool_size);
  const int status = prng_sample(prng, pool, known->pool_size, known->sample_size);
  const uint64_t next_output = prng_next(prng);
  prng_destroy(prng);
  int is_right = (status == 0 && next_output == known->next_output);
  for (size_t i = 0; i < known->sample_size; i++) {
    if (pool[i] != known->sample[i]) {
      is_right = 0;
    }
  }
  return report(is_right, known->name);
}

/**
 * Check that the pool still holds each number once, for every size of the sample
 * from none to all of them.
 *
 * @return int
 *   0 when every pool is whole, otherwise 1.
 */
static int check_pool_stays_whole(void) {
  struct prng *prng = prng_create(1);
  if (prng == NULL) {
    return report(0, "a generator could not be created");
  }
  const size_t pool_size = 50;
  int is_right = 1;
  for (size_t sample_size = 0; sample_size <= pool_size; sample_size++) {
    size_t pool[LARGEST_POOL];
    int counts[LARGEST_POOL] = {0};
    fill_pool(pool, pool_size);
    if (prng_sample(prng, pool, pool_size, sample_size) != 0) {
      is_right = 0;
    }
    for (size_t i = 0; i < pool_size; i++) {
      counts[pool[i]]++;
    }
    for (size_t i = 0; i < pool_size; i++) {
      if (counts[i] != 1) {
        is_right = 0;
      }
    }
  }
  prng_destroy(prng);
  return report(is_right, "the pool holds each number once after samples of 0 to 50");
}

/**
 * Check that every ordered pair of 2 out of 5 is equally likely.
 *
 * Each of the 20 pairs is expected 50,000 times. Its count has the variance
 * n * p * (1 - p), and must be within five standard deviations. The check compares
 * the squares, so it needs no square root.
 *
 * @return int
 *   0 when every count is, otherwise 1.
 */
static int check_pairs_are_equally_likely(void) {
  struct prng *prng = prng_create(2);
  if (prng == NULL) {
    return report(0, "a generator could not be created");
  }
  long counts[PAIR_POOL_SIZE][PAIR_POOL_SIZE] = {{0}};
  int is_right = 1;
  for (long i = 0; i < PAIR_SAMPLE_COUNT; i++) {
    size_t pool[PAIR_POOL_SIZE];
    fill_pool(pool, PAIR_POOL_SIZE);
    if (prng_sample(prng, pool, PAIR_POOL_SIZE, 2) != 0) {
      is_right = 0;
    }
    counts[pool[0]][pool[1]]++;
  }
  prng_destroy(prng);
  const double expected = (double)PAIR_SAMPLE_COUNT / PAIR_COUNT;
  const double variance = expected * (1.0 - 1.0 / PAIR_COUNT);
  const double largest_square = 5.0 * 5.0 * variance;
  for (int first = 0; first < PAIR_POOL_SIZE; first++) {
    for (int second = 0; second < PAIR_POOL_SIZE; second++) {
      // A number never comes twice in one sample.
      const double wanted = (first == second) ? 0.0 : expected;
      const double allowed = (first == second) ? 0.0 : largest_square;
      const double distance = (double)counts[first][second] - wanted;
      if (distance * distance > allowed) {
        printf("The pair %d, %d came up %ld times.\n", first, second, counts[first][second]);
        is_right = 0;
      }
    }
  }
  return report(is_right, "each of the 20 ordered pairs is equally likely");
}

/**
 * Check one refused call: it must return 1, and leave the pool and the generator
 * as they were.
 *
 * @param int has_generator
 *   0 to call it without a generator, otherwise 1.
 * @param int has_pool
 *   0 to call it without a pool, otherwise 1.
 * @param size_t sample_size
 *   The number of entries to draw from a pool of 3.
 * @param const char *name
 *   What is refused, for the pass or fail line.
 *
 * @return int
 *   0 when the call was refused, otherwise 1.
 */
static int check_refused(int has_generator, int has_pool, size_t sample_size, const char *name) {
  struct prng prng;
  struct prng untouched;
  prng_seed(&prng, 3);
  prng_seed(&untouched, 3);
  size_t pool[REFUSED_POOL_SIZE];
  fill_pool(pool, REFUSED_POOL_SIZE);
  struct prng *given_generator = (has_generator == 1) ? &prng : NULL;
  size_t *given_pool = (has_pool == 1) ? pool : NULL;
  const int status = prng_sample(given_generator, given_pool, REFUSED_POOL_SIZE, sample_size);
  const uint64_t output = prng_next(&prng);
  const uint64_t expected_output = prng_next(&untouched);
  int is_right = (status == 1 && output == expected_output);
  for (size_t i = 0; i < REFUSED_POOL_SIZE; i++) {
    if (pool[i] != i) {
      is_right = 0;
    }
  }
  return report(is_right, name);
}

/** {@inheritdoc} */
int run_sample_unit_tests(void) {
  // Run every check; one failure does not hide the ones after it.
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_samples) / sizeof(known_samples[0]); i++) {
    failures += check_known_sample(&known_samples[i]);
  }
  failures += check_pool_stays_whole();
  failures += check_pairs_are_equally_likely();
  failures += check_refused(0, 1, 2, "no generator is refused");
  failures += check_refused(1, 0, 2, "no pool is refused");
  failures += check_refused(1, 1, REFUSED_POOL_SIZE + 1, "more than the pool has is refused");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
