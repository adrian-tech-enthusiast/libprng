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
 * @file generator.c
 * @brief The generator xoshiro256**: create it, seed it, and draw a number from it.
 *
 * It follows figure 4 of the paper by Blackman and Vigna, with the constants of its tables
 * 2 and 3. prng.h has the link to it.
 *
 * The three draws stand together here, because a program calls nothing else so often. So the
 * compiler puts prng_next() in the place of its call: with a call into another file,
 * prng_next_double() took 3.7 ns instead of 2.9.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <allocator.h>
#include <num.h>
#include "generator.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG >= 53, "libprng needs a double of at least 53 bits: prng_next_double() puts 53 bits of an output into one");
_Static_assert(SIZE_MAX <= UINT64_MAX, "libprng needs a size_t of at most 64 bits: prng_sample() and prng_shuffle() count in a uint64_t");

/**
 * Fill the state of a generator with the first outputs of SplitMix64.
 *
 * They are the seeds of the first streams too.
 *
 * @param struct prng *prng
 *   The generator.
 * @param uint64_t seed
 *   The seed.
 */
static void fill_state(struct prng *prng, uint64_t seed) {
  for (size_t i = 0; i < STATE_WORDS; i++) {
    prng->state[i] = prng_child_seed(seed, i);
  }
}

/** {@inheritdoc} */
struct prng* prng_create(uint64_t seed) {
  struct prng *prng = allocator_allocate(1, sizeof(*prng));
  if (prng == NULL) {
    return NULL;
  }
  fill_state(prng, seed);
  return prng;
}

/** {@inheritdoc} */
void prng_destroy(struct prng *prng) {
  allocator_free(prng);
}

/** {@inheritdoc} */
enum prng_status prng_seed(struct prng *prng, uint64_t seed) {
  if (prng == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  fill_state(prng, seed);
  return PRNG_OK;
}

/**
 * Scramble a word of the state into an output: rotl(s1 * S, R) * T in figure 4 of the
 * paper, with S = 5, R = 7 and T = 9 from its table 3.
 *
 * @param uint64_t word
 *   The word.
 *
 * @return uint64_t
 *   The output.
 */
static uint64_t scrambled_word(uint64_t word) {
  uint64_t product = word * UINT64_C(5);
  uint64_t rotated = num_rotate_left64(product, 7);
  return rotated * UINT64_C(9);
}

/**
 * Move a generator to its next state: the engine of figure 4 in the paper, with A = 17 and
 * B = 45 from its table 2.
 *
 * @param struct prng *prng
 *   The generator.
 */
static void advance_state(struct prng *prng) {
  uint64_t *state = prng->state;

  // The shift needs the second word as it is before the lines below change it.
  uint64_t shifted = state[1] << 17;
  state[2] ^= state[0];
  state[3] ^= state[1];
  state[1] ^= state[2];
  state[0] ^= state[3];
  state[2] ^= shifted;
  state[3] = num_rotate_left64(state[3], 45);
}

/** {@inheritdoc} */
uint64_t prng_next(struct prng *prng) {
  if (prng == NULL) {
    return 0;
  }

  // The second word gives the output. With the first one, the numbers would be others.
  uint64_t output = scrambled_word(prng->state[1]);
  advance_state(prng);
  return output;
}

/** {@inheritdoc} */
double prng_next_double(struct prng *prng) {
  if (prng == NULL) {
    return (double)NAN;
  }
  uint64_t output = prng_next(prng);

  // A double has 53 bits, so it holds the upper 53 bits of the output exactly.
  uint64_t upper_bits = output >> 11;
  return (double)upper_bits * 0x1.0p-53;
}

/**
 * Count the outputs that a draw below a limit has to reject: 2^64 mod limit.
 *
 * The number of the other outputs is a multiple of the limit. So among them, each remainder
 * comes up equally often (algorithm 3 in section 3.1 of Lemire's paper).
 *
 * @param uint64_t limit
 *   The limit, at least 1.
 *
 * @return uint64_t
 *   The count, which is below 2^63.
 */
static uint64_t rejected_output_count(uint64_t limit) {
  // 2^64 doesn't fit into 64 bits, but 2^64 - limit does, and has the same remainder.
  uint64_t difference = UINT64_MAX - limit + 1;
  return difference % limit;
}

/** {@inheritdoc} */
uint64_t prng_next_below(struct prng *prng, uint64_t limit) {
  if (prng == NULL || limit == 0) {
    return PRNG_NO_NUMBER;
  }
  if (limit == 1) {
    return 0;
  }

  // Fewer than half of the outputs are rejected, so the loop ends soon. Only a state of
  // four zeros would never leave it. No seed gives that one, because its four words come
  // from different numbers and only one number is mixed into 0. No step leads to it either.
  uint64_t rejected_count = rejected_output_count(limit);
  uint64_t output = prng_next(prng);
  while (output < rejected_count) {
    output = prng_next(prng);
  }
  return output % limit;
}
