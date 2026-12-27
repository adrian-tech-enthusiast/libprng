/**
 * @file shuffle_unit_tests.c
 * @brief The unit tests of prng_shuffle().
 *
 * The known orders come from a second program, written from the published
 * algorithms alone, and checked against the known answers of seeds 0 and 42
 * before it was trusted here.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/prng_state.h"
#include "shuffle_unit_tests.h"

/**
 * The most entries a known order has.
 */
#define LARGEST_KNOWN_COUNT 10

/**
 * The entries of the entry-size check, and the largest size it uses.
 */
#define BYTE_TEST_COUNT 5
#define BYTE_LARGEST_ITEM_SIZE 40

/**
 * The entries of the uniformity check, and the seeds it runs over.
 */
#define ORDER_ENTRY_COUNT 3
#define ORDER_SEED_COUNT 600000
#define ORDER_COUNT 6

/**
 * Room for the name of a check: its text, and two numbers of up to 20 digits.
 */
#define REPORT_NAME_SIZE 96

/**
 * One order that a second program worked out.
 */
struct known_shuffle {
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
   * The number of entries in the array.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The array after the shuffle, holding the numbers from 0 on.
   *
   * @var size_t order[LARGEST_KNOWN_COUNT].
   */
  size_t order[LARGEST_KNOWN_COUNT];

  /**
   * The generator's next output after the shuffle: it shows how many outputs
   * the shuffle used.
   *
   * @var uint64_t next_output.
   */
  uint64_t next_output;
};

/**
 * The known orders.
 */
static const struct known_shuffle known_shuffles[] = {
  {"5 entries with seed 0", 0, 5, {3, 4, 1, 2, 0}, UINT64_C(0xbba5ad4a1f842e59)},
  {"10 entries with seed 42", 42, 10, {7, 3, 8, 9, 5, 6, 4, 1, 0, 2}, UINT64_C(0x9556615f775fbc3d)},
  {"8 entries with seed 12345", 12345, 8, {7, 2, 1, 6, 0, 4, 5, 3}, UINT64_C(0x4bb9d7cbb8dddebe)},
  {"2 entries with seed 42", 42, 2, {1, 0}, UINT64_C(0x6104d9866d113a7e)},
  {"1 entry with seed 7", 7, 1, {0}, UINT64_C(0xb358faf74ef9765a)},
  {"no entries with seed 42", 42, 0, {0}, UINT64_C(0x15780b2e0c2ec716)}
};

/**
 * The sizes the entry-size check shuffles with, in bytes.
 */
static const size_t byte_item_sizes[] = {1, 8, 24, 32, 40};

/**
 * The order of 5 entries with seed 42, from the second program.
 */
static const size_t byte_test_order[BYTE_TEST_COUNT] = {0, 1, 3, 4, 2};

/**
 * Check one known order, and the generator's next output after it.
 *
 * @param const struct known_shuffle *known
 *   The order.
 *
 * @return int
 *   0 when the order is right, otherwise 1.
 */
static int check_known_shuffle(const struct known_shuffle *known) {
  struct prng *prng = prng_create(known->seed);
  if (prng == NULL) {
    return unit_test_report("prng_shuffle()", 0, "a generator could not be created");
  }
  size_t pool[LARGEST_KNOWN_COUNT];
  // Fill the whole array with 99 first, a value no order holds, so a write
  // past the count shows up as a place that is no longer 99.
  for (size_t i = 0; i < LARGEST_KNOWN_COUNT; i++) {
    pool[i] = 99;
  }
  for (size_t i = 0; i < known->count; i++) {
    pool[i] = i;
  }
  const int status = prng_shuffle(prng, pool, known->count, sizeof(*pool));
  const uint64_t next_output = prng_next(prng);
  prng_destroy(prng);
  int is_right = (status == 0 && next_output == known->next_output);
  for (size_t i = 0; i < known->count; i++) {
    if (pool[i] != known->order[i]) {
      is_right = 0;
    }
  }
  for (size_t i = known->count; i < LARGEST_KNOWN_COUNT; i++) {
    if (pool[i] != 99) {
      is_right = 0;
    }
  }
  return unit_test_report("prng_shuffle()", is_right, known->name);
}

/**
 * Fill one byte array with a pattern that says which entry each byte came
 * from, so a swap that misses a byte shows in the comparison.
 *
 * @param unsigned char *bytes
 *   The array to fill.
 * @param size_t count
 *   The number of entries.
 * @param size_t item_size
 *   The size of one entry, in bytes.
 */
static void fill_byte_pattern(unsigned char *bytes, size_t count, size_t item_size) {
  for (size_t entry = 0; entry < count; entry++) {
    for (size_t offset = 0; offset < item_size; offset++) {
      int pattern_value = (int)entry * 31 + (int)offset * 7 + 1;
      bytes[entry * item_size + offset] = (unsigned char)pattern_value;
    }
  }
}

/**
 * Check one entry size: shuffling 5 entries of that size with seed 42 must
 * give the known order, byte for byte, and use the same outputs as any size.
 *
 * @param size_t item_size
 *   The size of one entry, in bytes.
 *
 * @return int
 *   0 when the shuffle is right, otherwise 1.
 */
static int check_item_size(size_t item_size) {
  struct prng *prng = prng_create(42);
  if (prng == NULL) {
    return unit_test_report("prng_shuffle()", 0, "a generator could not be created");
  }
  unsigned char original[BYTE_TEST_COUNT * BYTE_LARGEST_ITEM_SIZE];
  unsigned char actual[BYTE_TEST_COUNT * BYTE_LARGEST_ITEM_SIZE];
  unsigned char expected[BYTE_TEST_COUNT * BYTE_LARGEST_ITEM_SIZE];
  fill_byte_pattern(original, BYTE_TEST_COUNT, item_size);
  fill_byte_pattern(actual, BYTE_TEST_COUNT, item_size);
  const int status = prng_shuffle(prng, actual, BYTE_TEST_COUNT, item_size);
  const uint64_t next_output = prng_next(prng);
  prng_destroy(prng);
  // The expected array is the original pattern, read in the known order.
  for (size_t destination = 0; destination < BYTE_TEST_COUNT; destination++) {
    size_t source = byte_test_order[destination];
    memcpy(expected + destination * item_size, original + source * item_size, item_size);
  }
  const int bytes_match = (memcmp(actual, expected, BYTE_TEST_COUNT * item_size) == 0);
  char name[REPORT_NAME_SIZE];
  snprintf(name, sizeof(name), "an entry of %zu bytes is shuffled byte for byte", item_size);
  return unit_test_report("prng_shuffle()", (status == 0 && next_output == UINT64_C(0xfde6dc7fe2ec5e64) && bytes_match == 1), name);
}

/**
 * Check that counts of 0 and 1 draw nothing and change nothing, not even
 * the entries behind the count.
 *
 * @return int
 *   0 when both calls were inert, otherwise 1.
 */
static int check_empty_and_single(void) {
  struct prng *prng = prng_create(42);
  if (prng == NULL) {
    return unit_test_report("prng_shuffle()", 0, "a generator could not be created");
  }
  size_t pool[3] = {10, 20, 30};
  const int status_empty = prng_shuffle(prng, pool, 0, sizeof(*pool));
  const int status_single = prng_shuffle(prng, pool, 1, sizeof(*pool));
  const uint64_t next_output = prng_next(prng);
  prng_destroy(prng);
  const int statuses_ok = (status_empty == 0 && status_single == 0);
  const int pool_ok = (pool[0] == 10 && pool[1] == 20 && pool[2] == 30);
  const int is_right = (statuses_ok == 1 && next_output == UINT64_C(0x15780b2e0c2ec716) && pool_ok == 1);
  return unit_test_report("prng_shuffle()", is_right, "counts of 0 and 1 draw nothing and change nothing");
}

/**
 * Check that all 6 orders of 3 entries come up about equally often, over
 * 600,000 seeds. Each order is expected 100,000 times, and its count must
 * lie within five standard deviations. The check compares the squares, so
 * it needs no square root.
 *
 * @return int
 *   0 when every order is, otherwise 1.
 */
static int check_all_orders_equally_likely(void) {
  struct prng prng;
  long counts[ORDER_ENTRY_COUNT][ORDER_ENTRY_COUNT] = {{0}};
  int is_right = 1;
  for (uint64_t seed = 0; seed < ORDER_SEED_COUNT; seed++) {
    int failed_seeds = prng_seed(&prng, seed);
    size_t pool[ORDER_ENTRY_COUNT] = {0, 1, 2};
    const int status = prng_shuffle(&prng, pool, ORDER_ENTRY_COUNT, sizeof(*pool));
    if (failed_seeds != 0 || status != 0) {
      is_right = 0;
    }
    counts[pool[0]][pool[1]]++;
  }
  const double expected = (double)ORDER_SEED_COUNT / ORDER_COUNT;
  const double variance = expected * (1.0 - 1.0 / ORDER_COUNT);
  const double largest_square = 5.0 * 5.0 * variance;
  for (int first = 0; first < ORDER_ENTRY_COUNT; first++) {
    for (int second = 0; second < ORDER_ENTRY_COUNT; second++) {
      // An entry never comes twice in one order.
      const double wanted = (first == second) ? 0.0 : expected;
      const double allowed = (first == second) ? 0.0 : largest_square;
      const double distance = (double)counts[first][second] - wanted;
      if (distance * distance > allowed) {
        printf("The order starting %d, %d came up %ld times.\n", first, second, counts[first][second]);
        is_right = 0;
      }
    }
  }
  return unit_test_report("prng_shuffle()", is_right, "each of the 6 orders of 3 entries is equally likely");
}

/**
 * Check one refused call: it must return 1, and leave the array and the
 * generator as they were.
 *
 * @param int has_generator
 *   0 to call it without a generator, otherwise 1.
 * @param int has_items
 *   0 to call it without an array, otherwise 1.
 * @param size_t count
 *   The number of entries to claim.
 * @param size_t item_size
 *   The size of one entry to claim, in bytes.
 * @param const char *name
 *   What is refused, for the pass or fail line.
 *
 * @return int
 *   0 when the call was refused, otherwise 1.
 */
static int check_refused(int has_generator, int has_items, size_t count, size_t item_size, const char *name) {
  struct prng prng;
  struct prng untouched;
  int failed_seeds = prng_seed(&prng, 3);
  failed_seeds += prng_seed(&untouched, 3);
  size_t pool[3] = {10, 20, 30};
  struct prng *given_generator = (has_generator == 1) ? &prng : NULL;
  void *given_items = (has_items == 1) ? pool : NULL;
  const int status = prng_shuffle(given_generator, given_items, count, item_size);
  const uint64_t output = prng_next(&prng);
  const uint64_t expected_output = prng_next(&untouched);
  int is_right = (failed_seeds == 0 && status == 1 && output == expected_output);
  for (size_t i = 0; i < sizeof(pool) / sizeof(pool[0]); i++) {
    if (pool[i] != 10 + 10 * i) {
      is_right = 0;
    }
  }
  return unit_test_report("prng_shuffle()", is_right, name);
}

/** {@inheritdoc} */
int run_shuffle_unit_tests(void) {
  // Run every check; one failure does not hide the ones after it.
  int failures = 0;
  for (size_t i = 0; i < sizeof(known_shuffles) / sizeof(known_shuffles[0]); i++) {
    failures += check_known_shuffle(&known_shuffles[i]);
  }
  for (size_t i = 0; i < sizeof(byte_item_sizes) / sizeof(byte_item_sizes[0]); i++) {
    failures += check_item_size(byte_item_sizes[i]);
  }
  failures += check_empty_and_single();
  failures += check_all_orders_equally_likely();
  failures += check_refused(0, 1, 3, sizeof(size_t), "no generator is refused");
  failures += check_refused(1, 0, 3, sizeof(size_t), "no array is refused");
  failures += check_refused(1, 1, 3, 0, "an item size of 0 is refused");
  failures += check_refused(0, 1, 0, sizeof(size_t), "no generator is refused even for 0 entries");
  failures += check_refused(1, 0, 0, sizeof(size_t), "no array is refused even for 0 entries");
  failures += check_refused(1, 1, 0, 0, "an item size of 0 is refused even for 0 entries");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
