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
 * @file prng.h
 * @brief Random numbers that can be repeated: xoshiro256** with seeds from SplitMix64.
 *
 * The same seed gives the same numbers on every machine. A generator is a variable of the program,
 * and nothing has to be freed:
 *
 *    struct prng prng = prng_start(seed);
 *    double number = prng_next_double(&prng);
 *
 * It belongs to one thread at a time. Threads that draw at the same time have a generator each,
 * from prng_start_stream(). A copy of a generator gives the same numbers as the first one from
 * there on.
 *
 * The functions that can refuse a call say why: prng_status_codes.h has every answer. Nothing
 * changes then, not even the generator. Only prng_fill_between() can stop in the middle, when the
 * generator of the program gives a wrong number.
 *
 * A generator of zeros, such as one of a struct that was only cleared, was never started, and gives
 * no number. In each function, it is the same mistake as a NULL.
 *
 * The numbers aren't for secrets, such as keys and passwords, nor for a draw that somebody
 * has a reason to guess: a few outputs are enough to calculate all the others.
 *
 * @see https://doi.org/10.1145/3460772
 *   David Blackman and Sebastiano Vigna, "Scrambled Linear Pseudorandom Number
 *   Generators", 2021: the generator, and in section 5.3 its seeds. Also at
 *   https://arxiv.org/abs/1805.01407
 * @see https://prng.di.unimi.it/xoshiro256starstar.c
 *   The code of xoshiro256** by David Blackman and Sebastiano Vigna, 2018.
 * @see https://prng.di.unimi.it/splitmix.c
 *   The code of SplitMix64 by Sebastiano Vigna, 2015.
 * @see https://doi.org/10.1145/3230636
 *   Daniel Lemire, "Fast Random Integer Generation in an Interval", 2019. Also at
 *   https://arxiv.org/abs/1805.10941
 * @see https://doi.org/10.1145/364520.364540
 *   Richard Durstenfeld, "Algorithm 235: Random permutation", 1964.
 * @see https://doi.org/10.2307/2346567
 *   R. L. Plackett, "The Analysis of Permutations", 1975.
 */

#ifndef PRNG_H
#define PRNG_H

#include <stddef.h>
#include <stdint.h>
#include "prng_status_codes.h"

/**
 * The number of words in the state of a generator.
 */
#define PRNG_STATE_WORDS 4

/**
 * What prng_next_below() gives when it has no number. It is never a draw, because a draw is
 * below its limit, and no limit is above this value.
 */
#define PRNG_NO_NUMBER UINT64_MAX

/**
 * A generator between two numbers. prng_start() makes it. The fields are for the library only.
 */
struct prng {

  /**
   * The state, which is s in figure 4 of the paper. No generator that was started has four zeros,
   * so four of them say that nobody started it.
   *
   * @var uint64_t state[PRNG_STATE_WORDS].
   */
  uint64_t state[PRNG_STATE_WORDS];
};

/**
 * The entries that prng_sample_weighted() draws from, and their weights.
 */
struct prng_weighted_pool {

  /**
   * The weights: finite, and 0 or more. Only the ratio of two weights counts, as long as the
   * sum is from DBL_MIN to DBL_MAX / 2: prng_sample_weighted() says what happens outside.
   *
   * @var const double *weights.
   */
  const double *weights;

  /**
   * The number of weights.
   *
   * @var size_t weight_count.
   */
  size_t weight_count;

  /**
   * The entries. Each one is an index into the weights.
   *
   * @var size_t *entries.
   */
  size_t *entries;

  /**
   * The number of entries.
   *
   * @var size_t entry_count.
   */
  size_t entry_count;
};

/**
 * Start a generator. To start one again, give it a new value.
 *
 * @param uint64_t seed
 *   The seed. Every number is a good one.
 *
 * @return struct prng
 *   The generator.
 */
struct prng prng_start(uint64_t seed);

/**
 * Start the generator of a stream: prng_start() with the seed that prng_child_seed() gives. A sum
 * of the seed and the index would be a seed too, but two streams of two seeds could be the same
 * then.
 *
 * @param uint64_t seed
 *   The seed that all streams have in common.
 * @param uint64_t index
 *   The number of the stream, counted from 0.
 *
 * @return struct prng
 *   The generator.
 */
struct prng prng_start_stream(uint64_t seed, uint64_t index);

/**
 * Draw a number of 64 bits: one step of xoshiro256**, as figure 4 of the paper has it.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return uint64_t
 *   The number. Without a generator, and for one that nobody started, it is 0, and nothing tells
 *   that from a draw: every number of 64 bits is a good one.
 */
uint64_t prng_next(struct prng *prng);

/**
 * Draw a number from 0 to 1, without the 1.
 *
 * It is a multiple of 2^-53, made of the upper 53 bits of one output of prng_next(). This is
 * Vigna's way, from https://prng.di.unimi.it/
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return double
 *   The number. NaN without a generator, and for one that nobody started.
 */
double prng_next_double(struct prng *prng);

/**
 * Do what prng_next_double() does, in the form that other libraries ask for: a function that takes
 * a void pointer and gives a number from 0 to 1. So it can be handed over as it is, with the
 * generator as the context.
 *
 * @param void *generator
 *   The struct prng. The compiler can't notice another pointer.
 *
 * @return double
 *   The number. NaN without a generator, and for one that nobody started.
 */
double prng_uniform(void *generator);

/**
 * Draw a whole number below a limit, each one with the same chance.
 *
 * The remainder of an output alone would prefer the small numbers, because 2^64 isn't a
 * multiple of every limit. So the lowest outputs are rejected, and another one is drawn
 * (algorithm 3 in section 3.1 of Lemire's paper). For a limit of 1, the number is 0, and
 * nothing is drawn.
 *
 * @param struct prng *prng
 *   The generator.
 * @param uint64_t limit
 *   The limit: the number is from 0 to limit - 1.
 *
 * @return uint64_t
 *   The number. PRNG_NO_NUMBER without a generator, for one that nobody started, and for a limit of
 *   0.
 */
uint64_t prng_next_below(struct prng *prng, uint64_t limit);

/**
 * A generator of random numbers that belongs to the program: each call gives the next number, 0 or
 * more and less than 1. prng_uniform() is one.
 *
 * @param void *context
 *   What the program gave with the function, such as the state of its generator.
 *
 * @return double
 *   The number.
 */
typedef double (*prng_uniform_function)(void *context);

/**
 * Fill an array with random numbers between two limits: minimum + number * (maximum - minimum) for
 * each number of the generator, from the first value on.
 *
 * It takes any generator, so a library can fill its arrays with the one of its caller. With a
 * struct prng, the first two arguments are prng_uniform and its address.
 *
 * @param prng_uniform_function uniform
 *   The generator.
 * @param void *context
 *   What the generator gets. It may be NULL when the generator needs nothing.
 * @param double minimum
 *   The lower limit, which can come up.
 * @param double maximum
 *   The upper limit, which never comes up, also when a sum is rounded up to it: the next number
 *   below it stands there then. Its distance from the minimum is above 0 and finite.
 * @param double *values_out
 *   Receives the numbers.
 * @param size_t count
 *   How many.
 *
 * @return enum prng_status
 *   PRNG_OK.
 *   PRNG_BAD_ARGUMENT for no generator or no array, and for a maximum that isn't above the minimum.
 *   PRNG_NOT_FINITE for a limit that is NaN or infinite.
 *   PRNG_TOO_LARGE for more values than any array has, such as a count that went below 0, and for
 *   limits whose distance is infinite.
 *   PRNG_CALLBACK_FAILED when the generator gives a number that isn't in [0, 1). The values before
 *   it are new then, and the others are as they were. The numbers up to it are taken from the
 *   generator.
 */
enum prng_status prng_fill_between(prng_uniform_function uniform, void *context, double minimum, double maximum, double *values_out, size_t count);

/**
 * Draw several entries of a pool. Each draw takes one of the entries that are left, and all
 * of these have the same chance.
 *
 * Afterwards the first sample_size entries of the pool are the sample, in the order in which
 * they were drawn, and the rest is behind them. No entry is drawn twice.
 *
 * For each i from 0, the entry i changes places with the entry
 * i + prng_next_below(prng, pool_size - i). It is Durstenfeld's algorithm 235, but from the
 * first entry on.
 *
 * A sample as large as the pool is a shuffle: prng_shuffle() gives the same order for the same
 * seed.
 *
 * The pool isn't in order afterwards. A second sample of it is as random as the first one, but
 * another than that of a fresh pool. To draw places of an array, prng_sample_places() needs no
 * pool.
 *
 * With truly random outputs, every ordered sample would have the same chance. A generator
 * has 2^64 seeds, so right after a seed not every ordered sample of 10 out of 100 entries
 * can come up: there are more of these. In all, a generator has 2^256 - 1 states.
 *
 * @param struct prng *prng
 *   The generator.
 * @param size_t *pool
 *   The entries. They may be any numbers.
 * @param size_t pool_size
 *   The number of entries in the pool.
 * @param size_t sample_size
 *   The number of entries to draw, at most pool_size.
 *
 * @return enum prng_status
 *   PRNG_OK.
 *   PRNG_BAD_ARGUMENT for a NULL argument, and for a generator that nobody started.
 *   PRNG_TOO_LARGE for a pool that is larger than any memory.
 *   PRNG_TOO_FEW_ENTRIES for a sample larger than the pool.
 */
enum prng_status prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size);

/**
 * Draw several places of an array, none of them twice. The places are counted from 0.
 *
 * It takes the same numbers from the generator as prng_sample() with a pool of 0, 1, 2 and so on,
 * and gives the same sample, without the pool. It needs no memory, but its time grows with the
 * square of the sample: with 10,000 places, prng_sample() is the better one.
 *
 * @param struct prng *prng
 *   The generator.
 * @param size_t place_count
 *   The number of places to draw from, at most PTRDIFF_MAX: no array has more.
 * @param size_t *places_out
 *   Receives the sample, in the order in which it was drawn.
 * @param size_t sample_size
 *   The number of places to draw, at most place_count.
 *
 * @return enum prng_status
 *   PRNG_OK.
 *   PRNG_BAD_ARGUMENT for a NULL argument, and for a generator that nobody started.
 *   PRNG_TOO_LARGE for more places than any array has. A count that went below 0 is one of these.
 *   PRNG_TOO_FEW_ENTRIES for a sample larger than the number of places.
 */
enum prng_status prng_sample_places(struct prng *prng, size_t place_count, size_t *places_out, size_t sample_size);

/**
 * Draw several entries of a pool, each with a chance by its weight.
 *
 * Afterwards the first sample_size entries of the pool are the sample, in the order in which
 * they were drawn, and the rest is behind them. An entry is a place in the pool, and none is
 * drawn twice. When the same index stands at two places, it is two entries, and both can be
 * drawn. An entry is drawn with the chance weight / sum, where the sum is that of the entries
 * that aren't drawn yet: the Plackett-Luce model. An entry with the weight 0 is never drawn.
 *
 * For each draw, the weights of the entries that are left are added in their order, and one
 * prng_next_double() times that sum is the target. The first entry where the sum so far is
 * above the target is drawn. When rounding leaves none, it is the last entry with a weight
 * above 0. So each draw costs two walks through the entries that are left.
 *
 * The sums are rounded, so a chance is right to about 2^-53 for each weight that is added. A
 * weight that is lost in the sum of those before it has no chance until they are drawn: with
 * the weights 1 and 1e-300, the second entry never comes first.
 *
 * Such a chance needs a sum of at least DBL_MIN, the smallest double that has all its bits.
 * Below it, the target has only a few values, and the chances become coarse: of two weights
 * that are the smallest double of all, the first one is drawn in a quarter of the calls, and
 * not in half of them. Multiply all weights by the same large number then, such as 1e300. A
 * weight that is left alone is drawn, however small it is.
 *
 * The sum may be at most DBL_MAX / 2, because each draw adds the weights in another order,
 * and rounds in another way. Above this half, one of these sums could be infinite. Divide all
 * weights by the same number then, such as 1e300.
 *
 * To change the weights between two draws, draw one entry with each call. Before the next
 * call, let entries point to the entry behind it, and make entry_count smaller by one. With
 * the same weights, that gives the same entries as one call for all of them.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const struct prng_weighted_pool *pool
 *   The pool. Its entries change places, and its fields stay.
 * @param size_t sample_size
 *   The number of entries to draw, at most as many as have a weight above 0.
 *
 * @return enum prng_status
 *   PRNG_OK.
 *   PRNG_BAD_ARGUMENT for a NULL argument or array, for a generator that nobody started, for an
 *   entry that isn't an index into the weights, and for a weight of an entry that is negative.
 *   PRNG_NOT_FINITE for a weight of an entry that is NaN or infinite. PRNG_TOO_LARGE for entries
 *   whose weights have a sum above DBL_MAX / 2, and for an array that is larger than any memory.
 *   PRNG_TOO_FEW_ENTRIES when fewer entries have a weight above 0 than the sample needs.
 */
enum prng_status prng_sample_weighted(struct prng *prng, const struct prng_weighted_pool *pool, size_t sample_size);

/**
 * Draw several places of an array of weights, each with a chance by its weight, and none twice.
 *
 * It takes the same numbers from the generator as prng_sample_weighted() with a pool of all places
 * in their order, and gives the same sample, without the pool. It needs no memory. For a sample of
 * one, it is as fast; its time grows with the square of the sample.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const double *weights
 *   The weights: finite, and 0 or more. prng_sample_weighted() says more about them.
 * @param size_t weight_count
 *   The number of weights.
 * @param size_t *places_out
 *   Receives the sample, in the order in which it was drawn: each one is an index into the weights.
 * @param size_t sample_size
 *   The number of places to draw, at most as many as have a weight above 0.
 *
 * @return enum prng_status
 *   What prng_sample_weighted() gives for the same weights. After a refusal, places_out is as it
 *   was.
 */
enum prng_status prng_sample_weighted_places(struct prng *prng, const double *weights, size_t weight_count, size_t *places_out, size_t sample_size);

/**
 * Shuffle an array of any type: Algorithm P in section 3.4.2 of volume 2 of Knuth's The Art
 * of Computer Programming, the Fisher-Yates shuffle, but from the first entry on.
 *
 * It is a sample of all entries: for each i from 0, the entry i changes places with the entry
 * i + prng_next_below(prng, count - i). So prng_sample() with a sample as large as the pool gives
 * the same order for the same seed, and an array with 0 or 1 entries takes nothing from the
 * generator. A shuffle needs no memory, however large an entry is.
 *
 * For an array of size_t or double, prng_shuffle_sizes() and prng_shuffle_doubles() know the size
 * of an entry. Here, the compiler can't notice when the last two arguments are swapped.
 *
 * With truly random outputs, every order would have the same chance. A generator has 2^64
 * seeds, so right after a seed not every order of more than 20 entries can come up. In all,
 * a generator has 2^256 - 1 states, which is enough for the orders of 57 entries.
 *
 * @param struct prng *prng
 *   The generator.
 * @param void *items
 *   The array.
 * @param size_t count
 *   The number of entries in the array.
 * @param size_t item_size
 *   The size of an entry in bytes. It comes after the count, as in qsort().
 *
 * @return enum prng_status
 *   PRNG_OK.
 *   PRNG_BAD_ARGUMENT for a NULL argument, for a generator that nobody started, and for an
 *   item_size of 0. PRNG_TOO_LARGE for an array that is larger than any memory.
 */
enum prng_status prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size);

/**
 * Shuffle an array of size_t, as prng_shuffle() does.
 *
 * @param struct prng *prng
 *   The generator.
 * @param size_t *values
 *   The array.
 * @param size_t count
 *   The number of its values.
 *
 * @return enum prng_status
 *   What prng_shuffle() gives.
 */
enum prng_status prng_shuffle_sizes(struct prng *prng, size_t *values, size_t count);

/**
 * Shuffle an array of double, as prng_shuffle() does.
 *
 * @param struct prng *prng
 *   The generator.
 * @param double *values
 *   The array.
 * @param size_t count
 *   The number of its values.
 *
 * @return enum prng_status
 *   What prng_shuffle() gives.
 */
enum prng_status prng_shuffle_doubles(struct prng *prng, double *values, size_t count);

/**
 * Give the seed of a stream: output number index of SplitMix64, counted from 0.
 *
 * Every thread can calculate it, so many streams get their seeds from one, and share
 * nothing. The formula is mix(seed + (index + 1) * 0x9E3779B97F4A7C15).
 *
 * @param uint64_t seed
 *   The seed that all streams have in common.
 * @param uint64_t index
 *   The number of the stream, counted from 0.
 *
 * @return uint64_t
 *   The seed of the stream.
 */
uint64_t prng_child_seed(uint64_t seed, uint64_t index);

#endif // PRNG_H
