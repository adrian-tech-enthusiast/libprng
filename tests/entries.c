/**
 * @file entries.c
 * @brief Arrays of entries that a test can recognize again.
 */

#include <stddef.h>
#include "entries.h"

/** {@inheritdoc} */
void fill_entries(size_t *entries_out, size_t count) {
  for (size_t i = 0; i < count; i++) {
    entries_out[i] = i;
  }
}
