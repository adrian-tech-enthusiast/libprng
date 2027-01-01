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
 * @file sample_unit_tests.c
 * @brief The unit tests of prng_sample().
 *
 * generator_unit_tests.c says where the known samples come from.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/prng.h"
#include "entries.h"
#include "frequency.h"
#include "sample_unit_tests.h"

/**
 * The most entries of a pool here, and the most of a known sample.
 */
#define LARGEST_POOL 1000
#define LARGEST_KNOWN_SAMPLE 10

/**
 * The size of the pool that is counted after each sample.
 */
#define WHOLE_POOL 50

/**
 * The samples whose frequency is counted: 2 of 5 entries, in 20 different orders.
 */
#define PAIR_POOL 5
#define PAIR_CHANCE (1.0 / 20.0)
#define PAIR_TRIALS 1000000

/**
 * The samples that are compared with those of version 3.2.0: how many, the size of the largest
 * pool, and the checksum over all pools afterwards, with the output behind each sample.
 */
#define OLD_TRIALS 200000
#define OLD_POOL 64
#define OLD_CHECKSUM UINT64_C(0x62d63e5f715c1a05)

/**
 * One known sample.
 */
struct known_sample {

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
   * The size of the pool, which holds the numbers from 0 on.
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
   * The sample.
   *
   * @var size_t expected[LARGEST_KNOWN_SAMPLE].
   */
  size_t expected[LARGEST_KNOWN_SAMPLE];

  /**
   * The output after it: it shows how many outputs the sample took.
   *
   * @var uint64_t next_output.
   */
  uint64_t next_output;
};

/**
 * The known samples.
 */
static const struct known_sample known_samples[] = {
  {"5 of 52 with the seed 0", 0, 52, 5, {44, 9, 20, 2, 13}, UINT64_C(0xffef8375d9ebcaca)},
  {"5 of 52 with the seed 42", 42, 52, 5, {2, 49, 11, 28, 8}, UINT64_C(0xc50da53101795238)},
  {"all 10 with the seed 42", 42, 10, 10, {2, 1, 3, 7, 8, 9, 4, 0, 6, 5}, UINT64_C(0x9556615f775fbc3d)},
  {"8 of 1000 with the seed 12345", 12345, 1000, 8, {483, 617, 684, 819, 356, 81, 33, 467}, UINT64_C(0x62cea6a22cf0bd36)},
  {"the only one", 7, 1, 1, {0}, UINT64_C(0xb358faf74ef9765a)},
  {"none of 5", 42, 5, 0, {0}, UINT64_C(0x15780b2e0c2ec716)},
  {"none of an empty pool", 42, 0, 0, {0}, UINT64_C(0x15780b2e0c2ec716)},
};

/**
 * Make the pool that a known sample leaves behind: the numbers from 0 on, where each drawn
 * entry has changed places with the first one that was left.
 *
 * @param const struct known_sample *known
 *   The sample.
 * @param size_t *pool_out
 *   Receives LARGEST_POOL entries. Those behind the pool stay as they were.
 */
static void make_expected_pool(const struct known_sample *known, size_t *pool_out) {
  fill_entries(pool_out, LARGEST_POOL);
  for (size_t i = 0; i < known->sample_size; i++) {
    size_t place = i;
    while (place + 1 < known->pool_size && pool_out[place] != known->expected[i]) {
      place++;
    }
    pool_out[place] = pool_out[i];
    pool_out[i] = known->expected[i];
  }
}

/**
 * Check one known sample, the entries behind it, and how many outputs it takes.
 *
 * @param const struct known_sample *known
 *   The sample.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_known_sample(const struct known_sample *known) {
  size_t pool[LARGEST_POOL];
  fill_entries(pool, LARGEST_POOL);
  struct prng prng = prng_start(known->seed);
  enum prng_status status = prng_sample(&prng, pool, known->pool_size, known->sample_size);
  uint64_t output = prng_next(&prng);
  size_t expected[LARGEST_POOL];
  make_expected_pool(known, expected);
  int difference = memcmp(pool, expected, sizeof(pool));
  return unit_test_report(known->name, status == PRNG_OK && difference == 0 && output == known->next_output, "the sample is the known one, and the others are behind it");
}

/**
 * Tell whether a pool holds each number below its size once.
 *
 * @param const size_t *pool
 *   The pool.
 * @param size_t pool_size
 *   Its size, at most WHOLE_POOL.
 *
 * @return bool
 *   true when it does.
 */
static bool is_pool_whole(const size_t *pool, size_t pool_size) {
  bool has_seen[WHOLE_POOL] = {false};
  for (size_t i = 0; i < pool_size; i++) {
    if (pool[i] >= pool_size || has_seen[pool[i]]) {
      return false;
    }
    has_seen[pool[i]] = true;
  }
  return true;
}

/**
 * Check that no entry gets lost, for every size of a sample from none to the whole pool.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_pool_stays_whole(void) {
  size_t pool[WHOLE_POOL];
  fill_entries(pool, WHOLE_POOL);
  struct prng prng = prng_start(1);
  int failed_count = 0;
  for (size_t sample_size = 0; sample_size <= WHOLE_POOL; sample_size++) {
    enum prng_status status = prng_sample(&prng, pool, WHOLE_POOL, sample_size);
    bool is_whole = is_pool_whole(pool, WHOLE_POOL);
    failed_count += (status == PRNG_OK && is_whole) ? 0 : 1;
  }
  return unit_test_report("prng_sample()", failed_count == 0, "the pool still holds each entry once");
}

/**
 * Check that 200,000 samples are those of version 3.2.0, for each size of a pool and of a sample.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_old_samples(void) {
  uint64_t checksum = 0;
  int refused_count = 0;
  for (uint64_t seed = 0; seed < OLD_TRIALS; seed++) {
    size_t pool[OLD_POOL];
    fill_entries(pool, OLD_POOL);
    size_t pool_size = (size_t)(seed % OLD_POOL) + 1;
    size_t sample_size = (size_t)(seed / OLD_POOL) % (pool_size + 1);
    struct prng prng = prng_start(seed);
    enum prng_status status = prng_sample(&prng, pool, pool_size, sample_size);
    refused_count += (status == PRNG_OK) ? 0 : 1;
    for (size_t i = 0; i < OLD_POOL; i++) {
      checksum = checksum * 31 + pool[i];
    }
    checksum = checksum * 31 + prng_next(&prng);
  }
  return unit_test_report("prng_sample()", refused_count == 0 && checksum == OLD_CHECKSUM, "200,000 samples are those of version 3.2.0");
}

/**
 * Check that every ordered pair out of five entries comes up equally often.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_pairs(void) {
  long counts[PAIR_POOL * PAIR_POOL] = {0};
  struct prng prng = prng_start(2);
  int refused_count = 0;
  for (long i = 0; i < PAIR_TRIALS; i++) {
    size_t pool[PAIR_POOL];
    fill_entries(pool, PAIR_POOL);
    enum prng_status status = prng_sample(&prng, pool, PAIR_POOL, 2);
    refused_count += (status == PRNG_OK) ? 0 : 1;
    counts[pool[0] * PAIR_POOL + pool[1]]++;
  }

  // An entry can't be drawn twice.
  double chances[PAIR_POOL * PAIR_POOL];
  for (size_t i = 0; i < PAIR_POOL * PAIR_POOL; i++) {
    chances[i] = (i / PAIR_POOL == i % PAIR_POOL) ? 0.0 : PAIR_CHANCE;
  }
  size_t unlikely_count = count_unlikely(counts, chances, PAIR_POOL * PAIR_POOL, PAIR_TRIALS);
  return unit_test_report("prng_sample()", refused_count == 0 && unlikely_count == 0, "each of the 20 ordered pairs has the same chance");
}

/** {@inheritdoc} */
int run_sample_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_samples) / sizeof(known_samples[0]); i++) {
    failures += check_known_sample(&known_samples[i]);
  }
  failures += check_pool_stays_whole();
  failures += check_old_samples();
  failures += check_pairs();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
