/**
 * @file array.c
 * @brief Whether an array can exist, and how two entries of a pool change places.
 */

#include <stddef.h>
#include <stdint.h>
#include "array.h"

/** {@inheritdoc} */
int prng_internal_array_is_possible(size_t count, size_t item_size) {
  size_t largest_count = PTRDIFF_MAX / item_size;
  return count <= largest_count;
}

/** {@inheritdoc} */
void prng_internal_exchange_entries(size_t *pool, size_t first, size_t second) {
  size_t held = pool[first];
  pool[first] = pool[second];
  pool[second] = held;
}
