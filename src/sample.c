/**
 * @file sample.c
 * @brief Draw entries of a pool, none of them twice, each one with the same chance.
 *
 * It is the shuffle of Durstenfeld, from the first entry on, which stops when the sample is
 * full.
 */

#include <stddef.h>
#include "../include/prng.h"
#include "array.h"

/** {@inheritdoc} */
int prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size) {
  if (prng == NULL || pool == NULL || sample_size > pool_size) {
    return 1;
  }
  if (!prng_internal_array_is_possible(pool_size, sizeof(*pool))) {
    return 1;
  }

  // Each step draws one of the entries that are left, and puts it behind the sample.
  for (size_t i = 0; i < sample_size; i++) {
    size_t rest_count = pool_size - i;
    size_t drawn = i + (size_t)prng_next_below(prng, rest_count);
    prng_internal_exchange_entries(pool, i, drawn);
  }
  return 0;
}
