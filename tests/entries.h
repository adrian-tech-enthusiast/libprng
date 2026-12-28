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

#endif // ENTRIES_H
