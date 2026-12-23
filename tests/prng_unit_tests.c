/**
 * @file prng_unit_tests.c
 * @brief The unit tests of the prng library.
 *
 * They check the generator against the known answers of issue #1: the known
 * answers for seeds 0 and 42, the double and integer formulas, the derived
 * seeds, determinism, and the NULL and degenerate cases.
 */

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/prng.h"
#include "prng_unit_tests.h"

/**
 * The number of known answers the issue gives for each seed.
 */
#define PRNG_KNOWN_ANSWER_COUNT 5

/**
 * The number of draws per range check: enough to exercise the rejection.
 */
#define PRNG_RANGE_DRAW_COUNT 2000

/**
 * The number of indices the distinctness check uses.
 */
#define PRNG_DISTINCT_INDEX_COUNT 10

/**
 * The known answers of issue #1, checked by an independent implementation
 * when the library was written: the first five outputs for seed 0.
 */
static const uint64_t known_outputs_seed_0[PRNG_KNOWN_ANSWER_COUNT] = {
  UINT64_C(0x99ec5f36cb75f2b4),
  UINT64_C(0xbf6e1f784956452a),
  UINT64_C(0x1a5f849d4933e6e0),
  UINT64_C(0x6aa594f1262d2d2c),
  UINT64_C(0xbba5ad4a1f842e59),
};

/**
 * The known answers for seed 42, from the same place.
 */
static const uint64_t known_outputs_seed_42[PRNG_KNOWN_ANSWER_COUNT] = {
  UINT64_C(0x15780b2e0c2ec716),
  UINT64_C(0x6104d9866d113a7e),
  UINT64_C(0xae17533239e499a1),
  UINT64_C(0xecb8ad4703b360a1),
  UINT64_C(0xfde6dc7fe2ec5e64),
};

/**
 * The seeds the double and integer range checks draw from.
 */
static const uint64_t range_seeds[] = {0, 42, 12345};

/**
 * The n values the integer range check draws from: small values, powers of
 * two, and the extremes.
 */
static const uint64_t below_sizes[] = {
  2, 3, 5, 16, 43, 1000,
  UINT64_C(4294967296),            // 2^32.
  UINT64_C(9223372036854775808),   // 2^63.
  UINT64_C(9223372036854775809),   // 2^63 + 1: the rejection runs about half.
  UINT64_C(18446744073709551615),  // 2^64 - 1.
};

/**
 * The number of range seeds and below sizes, from the tables above.
 */
static const size_t range_seed_count = sizeof(range_seeds) / sizeof(range_seeds[0]);
static const size_t below_size_count = sizeof(below_sizes) / sizeof(below_sizes[0]);

/**
 * The seeds the reseeding check uses: a fresh generator and a reseeded one
 * must agree on them.
 */
static const uint64_t reseed_seeds[] = {0, 42};
static const size_t reseed_seed_count = sizeof(reseed_seeds) / sizeof(reseed_seeds[0]);

/**
 * Check one seed's known answers: the first five outputs of a generator
 * seeded with it must match the known answers exactly.
 *
 * Prints one line per output: PASS or FAIL, with the case name and, on a
 * mismatch, the expected and got values.
 *
 * @param uint64_t seed
 *   The seed the known answers are for.
 * @param const uint64_t expected[PRNG_KNOWN_ANSWER_COUNT]
 *   The five outputs, in order.
 * @param const char *case_name
 *   What the case is, for the pass or fail line.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_known_answers(uint64_t seed, const uint64_t expected[PRNG_KNOWN_ANSWER_COUNT], const char *case_name) {
  // Create the generator the known answers are for.
  struct prng *prng = prng_create(seed);
  if (prng == NULL) {
    printf("FAIL: %s (prng_create returned NULL)\n", case_name);
    return 1;
  }

  // Compare the first five outputs with the known answers.
  int failures = 0;
  for (size_t i = 0; i < PRNG_KNOWN_ANSWER_COUNT; i++) {
    uint64_t got = prng_next(prng);
    if (got == expected[i]) {
      printf("PASS: %s, output %zu\n", case_name, i);
    } else {
      printf("FAIL: %s, output %zu (expected %" PRIx64 ", got %" PRIx64 ")\n", case_name, i, expected[i], got);
      failures++;
    }
  }

  prng_destroy(prng);
  return failures;
}

/**
 * Check the double: the formula on the seed-0 known answer, and the range
 * [0, 1) over many draws for several seeds.
 *
 * Prints PASS or FAIL lines, one per check.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_double(void) {
  int failures = 0;

  // The formula on the seed-0 known answer: the expected first double. The
  // shift leaves 53 bits, so the value is exact.
  uint64_t first_output = known_outputs_seed_0[0];
  uint64_t top_bits = first_output >> 11;
  double expected_first = (double)top_bits * 0x1.0p-53;

  // The first double of a seed-0 generator must match it exactly.
  struct prng *prng = prng_create(0);
  if (prng == NULL) {
    printf("FAIL: the double formula (prng_create returned NULL)\n");
    return 1;
  }
  double first_double = prng_next_double(prng);
  prng_destroy(prng);
  if (first_double == expected_first) {
    printf("PASS: the first double matches the formula on the known answer\n");
  } else {
    printf("FAIL: the first double (expected %.20g, got %.20g)\n", expected_first, first_double);
    failures++;
  }

  // The range over many draws, for several seeds.
  for (size_t s = 0; s < range_seed_count; s++) {
    struct prng *range_prng = prng_create(range_seeds[s]);
    if (range_prng == NULL) {
      printf("FAIL: the double range (prng_create returned NULL)\n");
      failures++;
      continue;
    }
    int in_range = 1;
    for (size_t i = 0; i < PRNG_RANGE_DRAW_COUNT; i++) {
      double uniform = prng_next_double(range_prng);
      if ((uniform < 0.0) || (uniform >= 1.0)) {
        in_range = 0;
        break;
      }
    }
    prng_destroy(range_prng);
    if (in_range) {
      printf("PASS: the doubles stay in [0, 1) for seed %" PRIx64 "\n", range_seeds[s]);
    } else {
      printf("FAIL: a double left [0, 1) for seed %" PRIx64 "\n", range_seeds[s]);
      failures++;
    }
  }

  return failures;
}

/**
 * Tell whether many draws of prng_next_below() all stay below n.
 *
 * @param struct prng *prng
 *   The generator to draw from.
 * @param uint64_t n
 *   The limit that no draw may reach.
 *
 * @return int
 *   1 when every draw is below n, otherwise 0.
 */
static int draws_stay_below(struct prng *prng, uint64_t n) {
  for (size_t i = 0; i < PRNG_RANGE_DRAW_COUNT; i++) {
    uint64_t value = prng_next_below(prng, n);
    if (value >= n) {
      return 0;
    }
  }
  return 1;
}

/**
 * Check the integer range: for every n and seed, every draw stays below n.
 *
 * Prints PASS or FAIL lines, one per n and seed pair.
 *
 * @return int
 *   0 when every check passed, otherwise the number of failed checks.
 */
static int check_below_range(void) {
  int failures = 0;

  // The range: for every n and seed, every draw stays below n.
  for (size_t s = 0; s < range_seed_count; s++) {
    struct prng *prng = prng_create(range_seeds[s]);
    if (prng == NULL) {
      printf("FAIL: the integer range (prng_create returned NULL)\n");
      failures++;
      continue;
    }
    for (size_t k = 0; k < below_size_count; k++) {
      uint64_t n = below_sizes[k];
      if (draws_stay_below(prng, n) == 1) {
        printf("PASS: the integers stay in [0, %" PRIu64 ") for seed %" PRIx64 "\n", n, range_seeds[s]);
      } else {
        printf("FAIL: an integer left [0, %" PRIu64 ") for seed %" PRIx64 "\n", n, range_seeds[s]);
        failures++;
      }
    }
    prng_destroy(prng);
  }

  return failures;
}

/**
 * Check that both values of n = 2 appear over enough draws.
 *
 * Prints one PASS or FAIL line.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_below_two_values(void) {
  int failures = 0;

  // Both values of n = 2 appear over enough draws (a stuck generator would
  // give only one).
  struct prng *two_prng = prng_create(0);
  int saw_zero = 0;
  int saw_one = 0;
  for (size_t i = 0; i < 100; i++) {
    uint64_t value = prng_next_below(two_prng, 2);
    if (value == 0) {
      saw_zero = 1;
    }
    if (value == 1) {
      saw_one = 1;
    }
  }
  prng_destroy(two_prng);
  if ((saw_zero != 0) && (saw_one != 0)) {
    printf("PASS: both values of n = 2 appear\n");
  } else {
    printf("FAIL: n = 2 gave only one value\n");
    failures++;
  }

  return failures;
}

/**
 * Check determinism: two generators seeded alike give the same integers.
 *
 * Prints one PASS or FAIL line.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_below_determinism(void) {
  int failures = 0;

  // The same seed gives the same sequence.
  struct prng *first_prng = prng_create(42);
  struct prng *second_prng = prng_create(42);
  if ((first_prng == NULL) || (second_prng == NULL)) {
    printf("FAIL: the integer determinism (prng_create returned NULL)\n");
    failures++;
    prng_destroy(first_prng);
    prng_destroy(second_prng);
  } else {
    int same = 1;
    for (size_t i = 0; i < PRNG_RANGE_DRAW_COUNT; i++) {
      uint64_t first_value = prng_next_below(first_prng, 43);
      uint64_t second_value = prng_next_below(second_prng, 43);
      if (first_value != second_value) {
        same = 0;
        break;
      }
    }
    prng_destroy(first_prng);
    prng_destroy(second_prng);
    if (same != 0) {
      printf("PASS: the same seed gives the same integers\n");
    } else {
      printf("FAIL: the same seed gave different integers\n");
      failures++;
    }
  }

  return failures;
}

/**
 * Check the degenerate cases: n = 0 and n = 1 give 0 and consume no draw.
 *
 * Prints one PASS or FAIL line.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_below_degenerate(void) {
  int failures = 0;

  // The degenerate cases give 0 and consume no draw: the next raw output is
  // still the seed's first known answer.
  struct prng *degenerate_prng = prng_create(0);
  uint64_t empty_range = prng_next_below(degenerate_prng, 0);
  uint64_t one_value = prng_next_below(degenerate_prng, 1);
  uint64_t first_output = prng_next(degenerate_prng);
  prng_destroy(degenerate_prng);
  if ((empty_range == 0) && (one_value == 0) && (first_output == known_outputs_seed_0[0])) {
    printf("PASS: n = 0 and n = 1 give 0 and consume no draw\n");
  } else {
    printf("FAIL: a degenerate n gave a wrong value or consumed a draw\n");
    failures++;
  }

  return failures;
}

/**
 * Check the rejection with the range that throws away the most: 2^63 + 1 values.
 * The outputs below 2^64 mod (2^63 + 1), which is 2^63 - 1, must not be taken,
 * and that is almost every second one.
 *
 * Prints one PASS or FAIL line.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_below_rejection(void) {
  const uint64_t range_size = (UINT64_C(1) << 63) + 1;
  const uint64_t threshold = (UINT64_C(1) << 63) - 1;
  struct prng *prng = prng_create(42);
  struct prng *twin = prng_create(42);
  if (prng == NULL || twin == NULL) {
    printf("FAIL: the rejection (prng_create returned NULL)\n");
    prng_destroy(prng);
    prng_destroy(twin);
    return 1;
  }
  // The twin gives the same outputs, and the test itself throws them away.
  int rejected_count = 0;
  int wrong_count = 0;
  for (size_t i = 0; i < PRNG_RANGE_DRAW_COUNT; i++) {
    uint64_t output = prng_next(twin);
    while (output < threshold) {
      rejected_count++;
      output = prng_next(twin);
    }
    const uint64_t drawn = prng_next_below(prng, range_size);
    wrong_count += (drawn != output % range_size);
  }
  prng_destroy(prng);
  prng_destroy(twin);
  if (wrong_count != 0 || rejected_count == 0) {
    printf("FAIL: the rejection (%d wrong draws, %d outputs thrown away)\n", wrong_count, rejected_count);
    return 1;
  }
  printf("PASS: the rejection, with %d outputs thrown away\n", rejected_count);
  return 0;
}

/**
 * Check the integer in [0, n): the range for every n and seed, that both
 * values of n = 2 appear, determinism, and the degenerate cases.
 *
 * Prints PASS or FAIL lines, one per check.
 *
 * @return int
 *   0 when every check passed, otherwise the number of failed checks.
 */
static int check_below(void) {
  int failures = 0;
  failures += check_below_range();
  failures += check_below_two_values();
  failures += check_below_rejection();
  failures += check_below_determinism();
  failures += check_below_degenerate();
  return failures;
}

/**
 * Check the derived seeds: the state fill agrees with them, the same inputs
 * give the same seed, and different indices give different seeds.
 *
 * Prints PASS or FAIL lines, one per check.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_child_seed(void) {
  int failures = 0;

  // The state fill: a fresh generator's state holds the first four child
  // seeds (the state is filled with the first four SplitMix64 outputs, and
  // stream i is child i of the seed). The generator must be fresh: a draw
  // would advance the state past the fill.
  for (size_t s = 0; s < range_seed_count; s++) {
    struct prng *prng = prng_create(range_seeds[s]);
    if (prng == NULL) {
      printf("FAIL: the state fill (prng_create returned NULL)\n");
      failures++;
      continue;
    }
    int agrees = 1;
    for (size_t i = 0; i < PRNG_STATE_WORDS; i++) {
      if (prng->state[i] != prng_child_seed(range_seeds[s], i)) {
        agrees = 0;
      }
    }
    prng_destroy(prng);
    if (agrees != 0) {
      printf("PASS: the state fill agrees with prng_child_seed for seed %" PRIx64 "\n", range_seeds[s]);
    } else {
      printf("FAIL: the state fill disagrees with prng_child_seed for seed %" PRIx64 "\n", range_seeds[s]);
      failures++;
    }
  }

  // The same inputs give the same seed.
  uint64_t first_seed = prng_child_seed(42, 3);
  uint64_t second_seed = prng_child_seed(42, 3);
  if (first_seed == second_seed) {
    printf("PASS: the same inputs give the same child seed\n");
  } else {
    printf("FAIL: the same inputs gave different child seeds\n");
    failures++;
  }

  // Different indices give different seeds, for indices 0 to 9 of seed 42.
  uint64_t seeds[PRNG_DISTINCT_INDEX_COUNT];
  for (size_t i = 0; i < PRNG_DISTINCT_INDEX_COUNT; i++) {
    seeds[i] = prng_child_seed(42, i);
  }
  int all_distinct = 1;
  for (size_t i = 0; i < PRNG_DISTINCT_INDEX_COUNT; i++) {
    for (size_t j = i + 1; j < PRNG_DISTINCT_INDEX_COUNT; j++) {
      if (seeds[i] == seeds[j]) {
        all_distinct = 0;
      }
    }
  }
  if (all_distinct != 0) {
    printf("PASS: different indices give different child seeds\n");
  } else {
    printf("FAIL: two indices gave the same child seed\n");
    failures++;
  }

  return failures;
}

/**
 * Check reseeding: a generator reseeded with a seed must give the same
 * outputs as a fresh prng_create with the same seed, for seeds 0 and 42. A
 * reseed must replace the whole state, even after the generator has drawn.
 *
 * Prints PASS or FAIL lines, one per seed.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_reseed(void) {
  int failures = 0;

  for (size_t s = 0; s < reseed_seed_count; s++) {
    uint64_t seed = reseed_seeds[s];

    // The fresh generator: the reference stream.
    struct prng *fresh_prng = prng_create(seed);

    // The reused generator: it draws from another seed first, so the reseed
    // must replace the whole state.
    struct prng *reused_prng = prng_create(UINT64_C(12345));
    if ((fresh_prng == NULL) || (reused_prng == NULL)) {
      printf("FAIL: the reseeding (prng_create returned NULL)\n");
      failures++;
      prng_destroy(fresh_prng);
      prng_destroy(reused_prng);
      continue;
    }

    // Only the change of the state counts here, not the two numbers.
    (void)prng_next(reused_prng);
    (void)prng_next(reused_prng);
    prng_seed(reused_prng, seed);

    // The two must agree on the next many outputs.
    int same = 1;
    for (size_t i = 0; i < 100; i++) {
      uint64_t fresh_output = prng_next(fresh_prng);
      uint64_t reused_output = prng_next(reused_prng);
      if (fresh_output != reused_output) {
        same = 0;
        break;
      }
    }
    prng_destroy(fresh_prng);
    prng_destroy(reused_prng);

    if (same != 0) {
      printf("PASS: reseeding gives the same outputs for seed %" PRIx64 "\n", seed);
    } else {
      printf("FAIL: reseeding gave different outputs for seed %" PRIx64 "\n", seed);
      failures++;
    }
  }

  return failures;
}

/**
 * Check that the same seed gives the same raw stream: two generators seeded
 * alike agree on their first outputs.
 *
 * Prints one PASS or FAIL line.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_determinism(void) {
  struct prng *first_prng = prng_create(7);
  struct prng *second_prng = prng_create(7);
  if ((first_prng == NULL) || (second_prng == NULL)) {
    printf("FAIL: the raw determinism (prng_create returned NULL)\n");
    prng_destroy(first_prng);
    prng_destroy(second_prng);
    return 1;
  }

  int same = 1;
  for (size_t i = 0; i < 100; i++) {
    uint64_t first_output = prng_next(first_prng);
    uint64_t second_output = prng_next(second_prng);
    if (first_output != second_output) {
      same = 0;
      break;
    }
  }
  prng_destroy(first_prng);
  prng_destroy(second_prng);

  if (same != 0) {
    printf("PASS: the same seed gives the same raw stream\n");
    return 0;
  }
  printf("FAIL: the same seed gave different raw streams\n");
  return 1;
}

/**
 * Check the NULL handling: the value functions give 0, seed and destroy do
 * nothing.
 *
 * Prints one PASS or FAIL line.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_null(void) {
  uint64_t next_value = prng_next(NULL);
  double next_double = prng_next_double(NULL);
  uint64_t below_value = prng_next_below(NULL, 43);
  prng_seed(NULL, 42);
  prng_destroy(NULL);

  if ((next_value == 0) && (next_double == 0.0) && (below_value == 0)) {
    printf("PASS: the NULL generator gives 0, seed and destroy do nothing\n");
    return 0;
  }
  printf("FAIL: the NULL generator did not give 0\n");
  return 1;
}

/** {@inheritdoc} */
int run_prng_unit_tests(void) {
  int failures = 0;

  // The known answers of issue #1.
  failures += check_known_answers(UINT64_C(0), known_outputs_seed_0, "the known answers for seed 0");
  failures += check_known_answers(UINT64_C(42), known_outputs_seed_42, "the known answers for seed 42");

  // The formulas and the cases.
  failures += check_double();
  failures += check_below();
  failures += check_child_seed();
  failures += check_reseed();
  failures += check_determinism();
  failures += check_null();

  if (failures == 0) {
    return EXIT_SUCCESS;
  }
  return EXIT_FAILURE;
}
