/**
 * @file next_output.c
 * @brief A generator whose next output the test chooses.
 */

#include <stdint.h>
#include "../src/prng_state.h"
#include "next_output.h"

/**
 * What undoes a multiplication by 5, and one by 9: 5 * INVERSE_OF_5 is 1 modulo 2^64.
 */
#define INVERSE_OF_5 UINT64_C(0xCCCCCCCCCCCCCCCD)
#define INVERSE_OF_9 UINT64_C(0x8E38E38E38E38E39)

/** {@inheritdoc} */
void set_next_output(struct prng *prng, uint64_t output) {
  uint64_t rotated = output * INVERSE_OF_9;
  uint64_t product = (rotated >> 7) | (rotated << 57);
  prng->state[0] = 1;
  prng->state[1] = product * INVERSE_OF_5;
  prng->state[2] = 2;
  prng->state[3] = 3;
}
