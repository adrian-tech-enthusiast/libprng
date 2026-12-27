/**
 * @file seed.c
 * @brief SplitMix64: make the seed of each stream from one seed.
 *
 * It follows Vigna's code, and prng.h has the link to it.
 */

#include <stdint.h>
#include "../include/prng.h"

/**
 * What SplitMix64 adds to its state at each step: 2^64 divided by the golden ratio, as an
 * odd number.
 */
static const uint64_t splitmix64_golden = UINT64_C(0x9E3779B97F4A7C15);

/**
 * The first number that SplitMix64 multiplies by.
 */
static const uint64_t splitmix64_first_multiplier = UINT64_C(0xBF58476D1CE4E5B9);

/**
 * The second number that SplitMix64 multiplies by.
 */
static const uint64_t splitmix64_second_multiplier = UINT64_C(0x94D049BB133111EB);

/**
 * Mix a state of SplitMix64 into its output.
 *
 * @param uint64_t state
 *   The state.
 *
 * @return uint64_t
 *   The output.
 */
static uint64_t splitmix64_mix(uint64_t state) {
  uint64_t mixed = state;
  mixed = (mixed ^ (mixed >> 30)) * splitmix64_first_multiplier;
  mixed = (mixed ^ (mixed >> 27)) * splitmix64_second_multiplier;
  return mixed ^ (mixed >> 31);
}

/** {@inheritdoc} */
uint64_t prng_child_seed(uint64_t seed, uint64_t index) {
  uint64_t step_count = index + 1;
  uint64_t added = step_count * splitmix64_golden;
  uint64_t state = seed + added;
  return splitmix64_mix(state);
}
