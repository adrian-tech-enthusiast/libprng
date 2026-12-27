/**
 * @file prng_state.h
 * @brief What a generator holds.
 *
 * Only the library's own files use it, and the tests that need a certain output: they
 * write the state that gives it.
 */

#ifndef PRNG_STATE_H
#define PRNG_STATE_H

#include <stdint.h>
#include "../include/prng.h"

/**
 * The number of words in the state of xoshiro256**.
 */
#define STATE_WORDS 4

/**
 * A generator between two numbers.
 */
struct prng {

  /**
   * The state, which is s in figure 4 of the paper. It is never four zeros.
   *
   * @var uint64_t state[STATE_WORDS].
   */
  uint64_t state[STATE_WORDS];
};

#endif // PRNG_STATE_H
