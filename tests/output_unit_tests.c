/**
 * @file output_unit_tests.c
 * @brief The unit tests of what becomes of a certain output.
 *
 * No seed is known that gives an output at the exact edge of a rule. So these tests write
 * the state that gives it, with the header of `src/`.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <test.h>
#include "../src/prng_state.h"
#include "output_unit_tests.h"

/**
 * What undoes a multiplication by 5, and one by 9: 5 * INVERSE_OF_5 is 1 modulo 2^64.
 */
#define INVERSE_OF_5 UINT64_C(0xCCCCCCCCCCCCCCCD)
#define INVERSE_OF_9 UINT64_C(0x8E38E38E38E38E39)

/**
 * An output, and the double that it becomes.
 */
struct double_case {
  /**
   * The output.
   *
   * @var uint64_t output.
   */
  uint64_t output;

  /**
   * The double.
   *
   * @var double expected.
   */
  double expected;

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The doubles at both ends, and around the lowest bit that counts.
 */
static const struct double_case double_cases[] = {
  {0, 0.0, "prng_next_double(): the smallest output gives 0"},
  {0x7FF, 0.0, "prng_next_double(): the lowest 11 bits don't count"},
  {0x800, 0x1.0p-53, "prng_next_double(): the bit above them gives 2^-53"},
  {UINT64_MAX, 1.0 - 0x1.0p-53, "prng_next_double(): the largest output gives the last double below 1"},
};

/**
 * A limit, and the outputs around the edge where a draw rejects them.
 */
struct edge_case {
  /**
   * The limit.
   *
   * @var uint64_t limit.
   */
  uint64_t limit;

  /**
   * How many of the lowest outputs are rejected: 2^64 mod limit.
   *
   * @var uint64_t rejected_count.
   */
  uint64_t rejected_count;

  /**
   * What the case is.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The limits. With a power of two, no output is rejected.
 */
static const struct edge_case edge_cases[] = {
  {6, 4, "a draw below 6"},
  {1000, 616, "a draw below 1000"},
  {(UINT64_C(1) << 63) - 1, 2, "a draw below 2^63 - 1"},
  {UINT64_C(1) << 63, 0, "a draw below 2^63"},
  {(UINT64_C(1) << 63) + 1, (UINT64_C(1) << 63) - 1, "a draw below 2^63 + 1"},
  {UINT64_MAX, 1, "a draw below the largest limit"},
};

/**
 * Write a state that gives a certain output next.
 *
 * @param struct prng *prng
 *   The generator.
 * @param uint64_t output
 *   The output.
 */
static void set_next_output(struct prng *prng, uint64_t output) {
  uint64_t rotated = output * INVERSE_OF_9;
  uint64_t product = (rotated >> 7) | (rotated << 57);
  prng->state[0] = 1;
  prng->state[1] = product * INVERSE_OF_5;
  prng->state[2] = 2;
  prng->state[3] = 3;
}

/**
 * Check that an output becomes the double of its case.
 *
 * @param const struct double_case *value
 *   The case.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_double(const struct double_case *value) {
  struct prng prng;
  set_next_output(&prng, value->output);
  uint64_t output = prng_next(&prng);
  int failures = unit_test_report(value->name, output == value->output, "the state gives the output");
  set_next_output(&prng, value->output);
  double number = prng_next_double(&prng);
  return failures + unit_test_value(value->name, number, value->expected, 0.0);
}

/**
 * Check the first output that is taken, and the last one that is rejected: for that one,
 * the next output counts.
 *
 * @param const struct edge_case *edge
 *   The limit and its edge.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_edge(const struct edge_case *edge) {
  struct prng prng;
  set_next_output(&prng, edge->rejected_count);
  uint64_t drawn = prng_next_below(&prng, edge->limit);
  int failures = unit_test_report(edge->name, drawn == edge->rejected_count % edge->limit, "the first output behind the edge is taken");
  if (edge->rejected_count == 0) {
    return failures;
  }

  // The twin takes the rejected output away first.
  struct prng twin;
  set_next_output(&prng, edge->rejected_count - 1);
  set_next_output(&twin, edge->rejected_count - 1);
  uint64_t rejected = prng_next(&twin);
  uint64_t expected = prng_next_below(&twin, edge->limit);
  drawn = prng_next_below(&prng, edge->limit);
  int is_right = rejected == edge->rejected_count - 1 && drawn == expected;
  return failures + unit_test_report(edge->name, is_right, "the last output before the edge is rejected");
}

/** {@inheritdoc} */
int run_output_unit_tests(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(double_cases) / sizeof(double_cases[0]); i++) {
    failures += check_double(&double_cases[i]);
  }
  for (size_t i = 0; i < sizeof(edge_cases) / sizeof(edge_cases[0]); i++) {
    failures += check_edge(&edge_cases[i]);
  }
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
