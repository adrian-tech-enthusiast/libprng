/**
 * @file next_output.h
 * @brief A generator whose next output the test chooses.
 */

#ifndef NEXT_OUTPUT_H
#define NEXT_OUTPUT_H

#include <stdint.h>
#include "../src/prng_state.h"

/**
 * Write a state that gives a certain output next.
 *
 * @param struct prng *prng
 *   The generator.
 * @param uint64_t output
 *   The output.
 */
void set_next_output(struct prng *prng, uint64_t output);

#endif // NEXT_OUTPUT_H
