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
 * @file shuffle_unit_tests.c
 * @brief The unit tests of the shuffles.
 *
 * generator_unit_tests.c says where the known orders come from.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/prng.h"
#include "entries.h"
#include "shuffle_unit_tests.h"

/**
 * The most entries of a known order.
 */
#define LARGEST_KNOWN_COUNT 10

/**
 * The entries that are shuffled byte for byte, and their largest size.
 */
#define ITEM_COUNT 5
#define LARGEST_ITEM_SIZE 100

/**
 * The orders whose frequency is counted: the 24 of 4 entries. The first three entries tell the
 * order, so there is a count for each 3 of them, also for those that no order has.
 */
#define ORDER_ENTRIES 4
#define ORDER_COUNT 24
#define ORDER_PLACES (ORDER_ENTRIES * ORDER_ENTRIES * ORDER_ENTRIES)
#define ORDER_TRIALS 600000

/**
 * The limits for the chi-squared statistic of the 24 counts, which has 23 degrees of freedom. A
 * fair shuffle is between them 99 times out of 100: a sum above them is too uneven, and one below
 * them too even for chance.
 */
#define LEAST_CHI_SQUARED 9.26
#define MOST_CHI_SQUARED 44.18

/**
 * How many shuffles are compared with a sample.
 */
#define SAMPLE_TRIALS 20000

/**
 * Room for the line of a check.
 */
#define NAME_SIZE 96

/**
 * One known order.
 */
struct known_order {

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
   * The number of entries that are shuffled.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The whole array afterwards. The entries behind the count have to stay.
   *
   * @var size_t expected[LARGEST_KNOWN_COUNT].
   */
  size_t expected[LARGEST_KNOWN_COUNT];

  /**
   * The output after the shuffle: it shows how many outputs the shuffle took.
   *
   * @var uint64_t next_output.
   */
  uint64_t next_output;
};

/**
 * The known orders of the numbers from 0 on.
 */
static const struct known_order known_orders[] = {
  {"5 entries with the seed 0", 0, 5, {0, 3, 1, 2, 4, 5, 6, 7, 8, 9}, UINT64_C(0xbba5ad4a1f842e59)},
  {"10 entries with the seed 42", 42, 10, {2, 1, 3, 7, 8, 9, 4, 0, 6, 5}, UINT64_C(0x9556615f775fbc3d)},
  {"8 entries with the seed 12345", 12345, 8, {3, 6, 1, 0, 4, 2, 7, 5, 8, 9}, UINT64_C(0x4bb9d7cbb8dddebe)},
  {"2 entries with the seed 42", 42, 2, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, UINT64_C(0x6104d9866d113a7e)},
  {"2 entries with the seed 2", 2, 2, {1, 0, 2, 3, 4, 5, 6, 7, 8, 9}, UINT64_C(0xb9bb8042daedd58a)},
  {"one entry, which takes no output", 42, 1, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, UINT64_C(0x15780b2e0c2ec716)},
  {"no entry, which takes no output", 42, 0, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, UINT64_C(0x15780b2e0c2ec716)},
};

/**
 * The sizes of the entries that are shuffled byte for byte: around the 32 bytes that change
 * places at once, and around two times 32.
 */
static const size_t item_sizes[] = {1, 8, 31, 32, 33, 64, 65, LARGEST_ITEM_SIZE};

/**
 * Check one known order, and how many outputs it takes.
 *
 * @param const struct known_order *known
 *   The order.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_known_order(const struct known_order *known) {
  size_t entries[LARGEST_KNOWN_COUNT];
  fill_entries(entries, LARGEST_KNOWN_COUNT);
  struct prng prng = prng_start(known->seed);
  enum prng_status status = prng_shuffle(&prng, entries, known->count, sizeof(*entries));
  uint64_t output = prng_next(&prng);
  int difference = memcmp(entries, known->expected, LARGEST_KNOWN_COUNT * sizeof(entries[0]));
  return unit_test_report(known->name, status == PRNG_OK && difference == 0 && output == known->next_output, "the order is the known one");
}

/**
 * Check one known order with the functions that know the type of an entry.
 *
 * @param const struct known_order *known
 *   The order.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_typed_order(const struct known_order *known) {
  size_t entries[LARGEST_KNOWN_COUNT];
  fill_entries(entries, LARGEST_KNOWN_COUNT);
  struct prng prng = prng_start(known->seed);
  enum prng_status status = prng_shuffle_sizes(&prng, entries, known->count);
  uint64_t output = prng_next(&prng);
  int difference = memcmp(entries, known->expected, LARGEST_KNOWN_COUNT * sizeof(entries[0]));
  int failures = unit_test_report("prng_shuffle_sizes()", status == PRNG_OK && difference == 0 && output == known->next_output, known->name);
  double values[LARGEST_KNOWN_COUNT];
  for (size_t i = 0; i < LARGEST_KNOWN_COUNT; i++) {
    values[i] = (double)i + 0.5;
  }
  prng = prng_start(known->seed);
  status = prng_shuffle_doubles(&prng, values, known->count);
  output = prng_next(&prng);
  int wrong_count = 0;
  for (size_t i = 0; i < LARGEST_KNOWN_COUNT; i++) {
    double expected = (double)known->expected[i] + 0.5;
    wrong_count += (values[i] == expected) ? 0 : 1;
  }
  return failures + unit_test_report("prng_shuffle_doubles()", status == PRNG_OK && wrong_count == 0 && output == known->next_output, known->name);
}

/**
 * Give a byte of an entry. No two entries have the same bytes, and neither have two places
 * of one entry that are 32 bytes apart.
 *
 * @param size_t entry
 *   The number of the entry.
 * @param size_t offset
 *   The place in the entry.
 *
 * @return unsigned char
 *   The byte.
 */
static unsigned char item_byte(size_t entry, size_t offset) {
  size_t value = entry * 101 + offset;
  return (unsigned char)(value % 256);
}

/**
 * Count the bytes of an array that aren't those of the entries in a certain order.
 *
 * @param const unsigned char *bytes
 *   The array of ITEM_COUNT entries.
 * @param const size_t *order
 *   Which entry stands at each place.
 * @param size_t item_size
 *   The size of an entry.
 *
 * @return size_t
 *   The number of wrong bytes.
 */
static size_t count_wrong_bytes(const unsigned char *bytes, const size_t *order, size_t item_size) {
  size_t wrong_count = 0;
  for (size_t i = 0; i < ITEM_COUNT * item_size; i++) {
    unsigned char expected = item_byte(order[i / item_size], i % item_size);
    wrong_count += (bytes[i] == expected) ? 0 : 1;
  }
  return wrong_count;
}

/**
 * Check that whole entries of one size change places, byte for byte.
 *
 * @param size_t item_size
 *   The size.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_item_size(size_t item_size) {
  unsigned char bytes[ITEM_COUNT * LARGEST_ITEM_SIZE];
  for (size_t i = 0; i < ITEM_COUNT * item_size; i++) {
    bytes[i] = item_byte(i / item_size, i % item_size);
  }
  struct prng prng = prng_start(0);
  enum prng_status status = prng_shuffle(&prng, bytes, ITEM_COUNT, item_size);

  // The first known order has the same seed and the same number of entries.
  size_t wrong_count = count_wrong_bytes(bytes, known_orders[0].expected, item_size);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "entries of %zu bytes stay whole", item_size);
  return unit_test_report("prng_shuffle()", status == PRNG_OK && wrong_count == 0, name);
}

/**
 * Check that a shuffle is the sample of all entries: the same order, and as many outputs.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int compare_with_samples(void) {
  int wrong_count = 0;
  for (uint64_t seed = 0; seed < SAMPLE_TRIALS; seed++) {
    size_t shuffled[LARGEST_KNOWN_COUNT];
    size_t sampled[LARGEST_KNOWN_COUNT];
    fill_entries(shuffled, LARGEST_KNOWN_COUNT);
    fill_entries(sampled, LARGEST_KNOWN_COUNT);
    size_t count = (size_t)(seed % (LARGEST_KNOWN_COUNT + 1));
    struct prng shuffler = prng_start(seed);
    struct prng sampler = prng_start(seed);
    enum prng_status shuffle_status = prng_shuffle_sizes(&shuffler, shuffled, count);
    enum prng_status sample_status = prng_sample(&sampler, sampled, count, count);
    bool is_done = (shuffle_status == PRNG_OK && sample_status == PRNG_OK);
    int difference = memcmp(shuffled, sampled, sizeof(shuffled));
    uint64_t shuffler_output = prng_next(&shuffler);
    uint64_t sampler_output = prng_next(&sampler);
    wrong_count += (is_done && difference == 0 && shuffler_output == sampler_output) ? 0 : 1;
  }
  return unit_test_report("prng_shuffle_sizes()", wrong_count == 0, "a shuffle is the sample of all entries");
}

/**
 * Tell whether three entries begin an order, so that none of them is there twice.
 *
 * @param size_t place
 *   The place of their count.
 *
 * @return bool
 *   true when they do.
 */
static bool is_order(size_t place) {
  size_t first = place / (ORDER_ENTRIES * ORDER_ENTRIES);
  size_t second = place / ORDER_ENTRIES % ORDER_ENTRIES;
  size_t third = place % ORDER_ENTRIES;
  return first != second && first != third && second != third;
}

/**
 * Check that every order of four entries comes up equally often, when each shuffle has a seed of
 * its own.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_orders(void) {
  long counts[ORDER_PLACES] = {0};
  int refused_count = 0;
  for (long i = 0; i < ORDER_TRIALS; i++) {
    size_t entries[ORDER_ENTRIES];
    fill_entries(entries, ORDER_ENTRIES);
    struct prng prng = prng_start((uint64_t)i);
    enum prng_status status = prng_shuffle(&prng, entries, ORDER_ENTRIES, sizeof(*entries));
    refused_count += (status == PRNG_OK) ? 0 : 1;
    counts[(entries[0] * ORDER_ENTRIES + entries[1]) * ORDER_ENTRIES + entries[2]]++;
  }

  double expected = (double)ORDER_TRIALS / ORDER_COUNT;
  double chi_squared = 0.0;
  long impossible_count = 0;
  for (size_t i = 0; i < ORDER_PLACES; i++) {
    double distance = (double)counts[i] - expected;
    chi_squared += is_order(i) ? distance * distance / expected : 0.0;
    impossible_count += is_order(i) ? 0 : counts[i];
  }
  printf("The chi-squared statistic of the 24 orders is %.2f.\n", chi_squared);
  bool is_fair = (chi_squared > LEAST_CHI_SQUARED && chi_squared < MOST_CHI_SQUARED);
  return unit_test_report("prng_shuffle()", refused_count == 0 && impossible_count == 0 && is_fair, "each of the 24 orders has the same chance");
}

/** {@inheritdoc} */
int run_shuffle_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_orders) / sizeof(known_orders[0]); i++) {
    failures += check_known_order(&known_orders[i]);
    failures += check_typed_order(&known_orders[i]);
  }
  for (size_t i = 0; i < sizeof(item_sizes) / sizeof(item_sizes[0]); i++) {
    failures += check_item_size(item_sizes[i]);
  }
  failures += compare_with_samples();
  failures += check_orders();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
