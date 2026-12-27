/**
 * @file refusal_unit_tests.c
 * @brief The unit tests of what the library refuses.
 *
 * After each refusal, the generator and the array have to be as they were.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/prng_state.h"
#include "refusal_unit_tests.h"

/**
 * The number of entries in the arrays here.
 */
#define ENTRY_COUNT 3

/**
 * The largest array of numbers that can exist, and the largest one of bytes.
 */
#define MOST_NUMBERS (PTRDIFF_MAX / sizeof(size_t))
#define MOST_BYTES ((size_t)PTRDIFF_MAX)

/**
 * The seed of the generators here.
 */
#define SEED 3

/**
 * The entries before each call.
 */
static const size_t first_entries[ENTRY_COUNT] = {0, 1, 2};

/**
 * Good weights for them.
 */
static const double good_weights[ENTRY_COUNT] = {1.0, 2.0, 3.0};

/**
 * Entries of which the last one lies right behind the weights.
 */
static const size_t entries_outside[ENTRY_COUNT] = {1, 2, 3};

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
 * Check that a generator and an array are as they were.
 *
 * @param const char *name
 *   What was refused.
 * @param int status
 *   What the refused call gave.
 * @param const struct prng *prng
 *   The generator, which started with SEED.
 * @param const size_t *entries
 *   The array, which started as given in expected.
 * @param const size_t *expected
 *   What it has to hold.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_unchanged(const char *name, int status, const struct prng *prng, const size_t *entries, const size_t *expected) {
  struct prng untouched;
  int failed = prng_seed(&untouched, SEED);
  int state_difference = memcmp(prng, &untouched, sizeof(untouched));
  int entry_difference = memcmp(entries, expected, ENTRY_COUNT * sizeof(*entries));
  int is_unchanged = failed == 0 && state_difference == 0 && entry_difference == 0;
  return unit_test_report(name, status == 1 && is_unchanged, "it is refused, and nothing changes");
}

/**
 * Check every refused pool of prng_sample().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_samples(void) {
  struct prng prng;
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  int failures = 0;
  for (size_t i = 0; i < sizeof(refused_samples) / sizeof(refused_samples[0]); i++) {
    const struct refused_sample *refused = &refused_samples[i];
    failures += prng_seed(&prng, SEED);
    int status = prng_sample(&prng, entries, refused->pool_size, refused->sample_size);
    failures += check_unchanged(refused->name, status, &prng, entries, first_entries);
  }
  return failures;
}

/**
 * Check every refused array of prng_shuffle().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_shuffles(void) {
  struct prng prng;
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  int failures = 0;
  for (size_t i = 0; i < sizeof(refused_shuffles) / sizeof(refused_shuffles[0]); i++) {
    const struct refused_shuffle *refused = &refused_shuffles[i];
    failures += prng_seed(&prng, SEED);
    int status = prng_shuffle(&prng, entries, refused->count, refused->item_size);
    failures += check_unchanged(refused->name, status, &prng, entries, first_entries);
  }
  return failures;
}

/**
 * Check one refused pool of prng_sample_weighted().
 *
 * @param const char *name
 *   What is wrong with it.
 * @param const struct prng_weighted_pool *pool
 *   The pool.
 * @param const size_t *entries
 *   Its array, also when the pool doesn't have it.
 * @param const size_t *expected
 *   What the array has to hold afterwards.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_pool(const char *name, const struct prng_weighted_pool *pool, const size_t *entries, const size_t *expected) {
  struct prng prng;
  int failures = prng_seed(&prng, SEED);
  int status = prng_sample_weighted(&prng, pool, 1);
  return failures + check_unchanged(name, status, &prng, entries, expected);
}

/**
 * Check every refused pool of prng_sample_weighted(), but for the weights themselves.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_pools(void) {
  size_t entries[ENTRY_COUNT];
  memcpy(entries, first_entries, sizeof(entries));
  struct prng_weighted_pool pool = {good_weights, ENTRY_COUNT, entries, ENTRY_COUNT};
  int failures = check_refused_pool("no pool", NULL, entries, first_entries);
  pool.weights = NULL;
  failures += check_refused_pool("a pool without weights", &pool, entries, first_entries);
  pool.weights = good_weights;
  pool.entries = NULL;
  failures += check_refused_pool("a pool without entries", &pool, entries, first_entries);
  pool.entries = entries;
  pool.weight_count = PTRDIFF_MAX / sizeof(double) + 1;
  failures += check_refused_pool("one weight more than can exist", &pool, entries, first_entries);
  pool.weight_count = ENTRY_COUNT;
  pool.entry_count = MOST_NUMBERS + 1;
  failures += check_refused_pool("one entry more than can exist", &pool, entries, first_entries);
  pool.entry_count = ENTRY_COUNT;
  memcpy(entries, entries_outside, sizeof(entries));
  return failures + check_refused_pool("an entry right behind the weights", &pool, entries, entries_outside);
}

/**
 * Check that the largest arrays that can exist are accepted. Nobody has one, so the calls
 * draw nothing, and touch nothing.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_largest_pool(void) {
  struct prng prng;
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  int status = prng_seed(&prng, SEED);
  status += prng_sample(&prng, entries, MOST_NUMBERS, 0);
  return unit_test_report("prng_sample()", status == 0, "it accepts the largest pool that can exist");
}

/**
 * Check every call without a generator, and a draw below 0.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_no_number(void) {
  size_t entries[ENTRY_COUNT] = {0, 1, 2};
  struct prng_weighted_pool pool = {good_weights, ENTRY_COUNT, entries, ENTRY_COUNT};
  int refused_count = prng_seed(NULL, SEED);
  refused_count += prng_sample(NULL, entries, ENTRY_COUNT, 1);
  refused_count += prng_sample_weighted(NULL, &pool, 1);
  refused_count += prng_shuffle(NULL, entries, ENTRY_COUNT, sizeof(*entries));
  int failures = unit_test_report("the calls with a status", refused_count == 4, "each one refuses to work without a generator");

  double number = prng_next_double(NULL);
  int is_missing = isnan(number);
  failures += unit_test_report("prng_next_double()", is_missing, "it gives NAN without a generator");
  uint64_t drawn = prng_next_below(NULL, 6);
  failures += unit_test_report("prng_next_below()", drawn == PRNG_NO_NUMBER, "it has no number without a generator");

  struct prng prng;
  failures += prng_seed(&prng, SEED);
  drawn = prng_next_below(&prng, 0);
  int status = (drawn == PRNG_NO_NUMBER) ? 1 : 0;
  return failures + check_unchanged("a draw below 0", status, &prng, entries, first_entries);
}

/** {@inheritdoc} */
int run_refusal_unit_tests(void) {
  int failures = check_refused_samples();
  failures += check_refused_shuffles();
  failures += check_refused_pools();
  failures += check_largest_pool();
  failures += check_no_number();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
