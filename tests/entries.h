/**
 * @file entries.h
 * @brief Arrays of entries that a test can recognize again.
 */

#ifndef ENTRIES_H
#define ENTRIES_H

#include <stddef.h>

/**
 * Fill an array with the numbers from 0 on.
 *
 * @param size_t *entries_out
 *   Receives the numbers.
 * @param size_t count
 *   How many.
 */
void fill_entries(size_t *entries_out, size_t count);

/**
 * Tell whether two arrays hold the same numbers in the same order.
 *
 * @param const size_t *entries
 *   One array.
 * @param const size_t *expected
 *   The other one.
 * @param size_t count
 *   The number of entries in each.
 *
 * @return int
 *   1 when they do, otherwise 0.
 */
int are_same_entries(const size_t *entries, const size_t *expected, size_t count);

#endif // ENTRIES_H
