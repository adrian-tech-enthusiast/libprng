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

/** {@inheritdoc} */
int are_same_entries(const size_t *entries, const size_t *expected, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (entries[i] != expected[i]) {
      return 0;
    }
  }
  return 1;
}
