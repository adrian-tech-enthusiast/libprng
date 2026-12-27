/**
 * @file prng.c
 * @brief Random numbers that can be repeated: xoshiro256** with seeds from SplitMix64.
 *
 * The generator follows figure 4 of the paper by Blackman and Vigna, with the constants of
 * its tables 2 and 3. The seeds follow Vigna's code of SplitMix64. prng.h has the links to
 * both.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include "prng_state.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG >= 53, "libprng needs a double of at least 53 bits: prng_next_double() puts 53 bits of an output into one");
_Static_assert(SIZE_MAX <= UINT64_MAX, "libprng needs a size_t of at most 64 bits: prng_sample() and prng_shuffle() count in an uint64_t");

/**
 * What SplitMix64 adds to its state at each step: 2^64 divided by the golden ratio, as an
 * odd number.
 */
static const uint64_t splitmix64_golden = UINT64_C(0x9E3779B97F4A7C15);

/**
 * The first number that SplitMix64 multiplies by.
 */
static const uint64_t splitmix64_first_multiplier = UINT64_C(0xBF58476D1CE4E5B9);

/**
 * The second number that SplitMix64 multiplies by.
 */
static const uint64_t splitmix64_second_multiplier = UINT64_C(0x94D049BB133111EB);

/**
 * The size of the blocks in which two entries of a shuffle change places, in bytes. A block
 * is on the stack, so a shuffle needs no memory, however large an entry is.
 */
#define SHUFFLE_BLOCK_SIZE 32

/**
 * Rotate a value to the left: rotl(x, k) in the code of the authors.
 *
 * @param uint64_t value
 *   The value.
 * @param unsigned bit_count
 *   By how many bits, from 1 to 63.
 *
 * @return uint64_t
 *   The rotated value.
 */
static uint64_t rotate_left(uint64_t value, unsigned bit_count) {
  uint64_t upper_part = value << bit_count;
  uint64_t lower_part = value >> (64 - bit_count);
  return upper_part | lower_part;
}

/**
 * Mix a state of SplitMix64 into its output.
 *
 * @param uint64_t state
 *   The state.
 *
 * @return uint64_t
 *   The output.
 */
static uint64_t splitmix64_mix(uint64_t state) {
  uint64_t mixed = state;
  mixed = (mixed ^ (mixed >> 30)) * splitmix64_first_multiplier;
  mixed = (mixed ^ (mixed >> 27)) * splitmix64_second_multiplier;
  return mixed ^ (mixed >> 31);
}

/**
 * Fill the state of a generator with the first outputs of SplitMix64.
 *
 * They are the seeds of the first streams too.
 *
 * @param struct prng *prng
 *   The generator.
 * @param uint64_t seed
 *   The seed.
 */
static void prng_fill_state(struct prng *prng, uint64_t seed) {
  for (size_t i = 0; i < STATE_WORDS; i++) {
    prng->state[i] = prng_child_seed(seed, i);
  }
}

/** {@inheritdoc} */
struct prng* prng_create(uint64_t seed) {
  struct prng *prng = allocator_allocate(1, sizeof(*prng));
  if (prng == NULL) {
    return NULL;
  }
  prng_fill_state(prng, seed);
  return prng;
}

/** {@inheritdoc} */
void prng_destroy(struct prng *prng) {
  allocator_free(prng);
}

/** {@inheritdoc} */
int prng_seed(struct prng *prng, uint64_t seed) {
  if (prng == NULL) {
    return 1;
  }
  prng_fill_state(prng, seed);
  return 0;
}

/**
 * Scramble a word of the state into an output: rotl(s1 * S, R) * T in figure 4 of the
 * paper, with S = 5, R = 7 and T = 9 from its table 3.
 *
 * @param uint64_t word
 *   The word.
 *
 * @return uint64_t
 *   The output.
 */
static uint64_t scrambled_word(uint64_t word) {
  uint64_t product = word * UINT64_C(5);
  uint64_t rotated = rotate_left(product, 7);
  return rotated * UINT64_C(9);
}

/**
 * Move a generator to its next state: the engine of figure 4 in the paper, with A = 17 and
 * B = 45 from its table 2.
 *
 * @param struct prng *prng
 *   The generator.
 */
static void prng_advance(struct prng *prng) {
  uint64_t *state = prng->state;

  // The shift needs the second word as it is before the lines below change it.
  uint64_t shifted = state[1] << 17;
  state[2] ^= state[0];
  state[3] ^= state[1];
  state[1] ^= state[2];
  state[0] ^= state[3];
  state[2] ^= shifted;
  state[3] = rotate_left(state[3], 45);
}

/**
 * Draw an output from a generator that is there.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return uint64_t
 *   The output.
 */
static uint64_t prng_draw_output(struct prng *prng) {
  // The second word gives the output. With the first one, the numbers would be others.
  uint64_t output = scrambled_word(prng->state[1]);
  prng_advance(prng);
  return output;
}

/** {@inheritdoc} */
uint64_t prng_next(struct prng *prng) {
  if (prng == NULL) {
    return 0;
  }
  return prng_draw_output(prng);
}

/** {@inheritdoc} */
double prng_next_double(struct prng *prng) {
  if (prng == NULL) {
    return NAN;
  }
  uint64_t output = prng_draw_output(prng);

  // A double has 53 bits, so it holds the upper 53 bits of the output exactly.
  uint64_t upper_bits = output >> 11;
  return (double)upper_bits * 0x1.0p-53;
}

/**
 * Count the outputs that a draw below a limit has to reject: 2^64 mod limit.
 *
 * The number of the other outputs is a multiple of the limit. So among them, each remainder
 * comes up equally often (algorithm 3 in section 3.1 of Lemire's paper).
 *
 * @param uint64_t limit
 *   The limit, at least 1.
 *
 * @return uint64_t
 *   The count, which is below 2^63.
 */
static uint64_t rejected_output_count(uint64_t limit) {
  // 2^64 doesn't fit into 64 bits, but 2^64 - limit does, and has the same remainder.
  uint64_t difference = UINT64_MAX - limit + 1;
  return difference % limit;
}

/** {@inheritdoc} */
uint64_t prng_next_below(struct prng *prng, uint64_t limit) {
  if (prng == NULL || limit == 0) {
    return PRNG_NO_NUMBER;
  }
  if (limit == 1) {
    return 0;
  }

  // Fewer than half of the outputs are rejected, so the loop ends soon. Only a state of
  // four zeros would never leave it. No seed gives that one, because its four words come
  // from different numbers and only one number is mixed into 0. No step leads to it either.
  uint64_t rejected_count = rejected_output_count(limit);
  uint64_t output = prng_draw_output(prng);
  while (output < rejected_count) {
    output = prng_draw_output(prng);
  }
  return output % limit;
}

/**
 * Tell whether an array of this size can exist. A count that a failed call gave, such as
 * (size_t)-1, is refused by this.
 *
 * @param size_t count
 *   The number of its entries.
 * @param size_t item_size
 *   The size of an entry in bytes, at least 1.
 *
 * @return int
 *   1 when it can, otherwise 0: no array has more than PTRDIFF_MAX bytes, because two
 *   pointers into it couldn't be subtracted then.
 */
static int is_array_possible(size_t count, size_t item_size) {
  size_t largest_count = PTRDIFF_MAX / item_size;
  return count <= largest_count;
}

/**
 * Let two entries of a pool change places.
 *
 * @param size_t *pool
 *   The pool.
 * @param size_t first
 *   The position of one entry.
 * @param size_t second
 *   The position of the other one; may be the same.
 */
static void exchange_entries(size_t *pool, size_t first, size_t second) {
  size_t held = pool[first];
  pool[first] = pool[second];
  pool[second] = held;
}

/** {@inheritdoc} */
int prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size) {
  if (prng == NULL || pool == NULL || sample_size > pool_size) {
    return 1;
  }
  if (!is_array_possible(pool_size, sizeof(*pool))) {
    return 1;
  }

  // Each step draws one of the entries that are left, and puts it behind the sample.
  for (size_t i = 0; i < sample_size; i++) {
    size_t rest_count = pool_size - i;
    size_t drawn = i + (size_t)prng_next_below(prng, rest_count);
    exchange_entries(pool, i, drawn);
  }
  return 0;
}

/**
 * Tell whether a number is finite, and 0 or more.
 *
 * @param double value
 *   The number.
 *
 * @return int
 *   1 when it is, otherwise 0.
 */
static int is_finite_non_negative(double value) {
  return isfinite(value) && value >= 0.0;
}

/**
 * Tell whether a pool has both of its arrays.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool.
 *
 * @return int
 *   1 when it has, otherwise 0.
 */
static int weighted_pool_has_arrays(const struct prng_weighted_pool *pool) {
  if (pool->weights == NULL || pool->entries == NULL) {
    return 0;
  }
  if (!is_array_possible(pool->weight_count, sizeof(*pool->weights))) {
    return 0;
  }
  return is_array_possible(pool->entry_count, sizeof(*pool->entries));
}

/**
 * Look up the weight of an entry that nobody has checked yet.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool, with both of its arrays.
 * @param size_t position
 *   The position of the entry in the pool.
 *
 * @return double
 *   The weight. NAN for an entry that isn't an index into the weights.
 */
static double weighted_pool_look_up(const struct prng_weighted_pool *pool, size_t position) {
  size_t entry = pool->entries[position];
  if (entry >= pool->weight_count) {
    return NAN;
  }
  return pool->weights[entry];
}

/**
 * Tell whether a pool can give a sample: each of its weights is finite and not negative,
 * their sum is finite, and enough of them are above 0.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool, with both of its arrays.
 * @param size_t sample_size
 *   The number of entries to draw.
 *
 * @return int
 *   1 when it can, otherwise 0.
 */
static int weighted_pool_can_give(const struct prng_weighted_pool *pool, size_t sample_size) {
  double sum = 0.0;
  size_t drawable_count = 0;
  for (size_t i = 0; i < pool->entry_count; i++) {
    double weight = weighted_pool_look_up(pool, i);
    if (!is_finite_non_negative(weight)) {
      return 0;
    }
    sum += weight;
    if (weight > 0.0) {
      drawable_count++;
    }
  }
  return isfinite(sum) && sample_size <= drawable_count;
}

/**
 * Add the weights of a pool, in the order of its entries.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool.
 *
 * @return double
 *   The sum.
 */
static double weighted_pool_sum(const struct prng_weighted_pool *pool) {
  double sum = 0.0;
  for (size_t i = 0; i < pool->entry_count; i++) {
    sum += pool->weights[pool->entries[i]];
  }
  return sum;
}

/**
 * Find the first entry where the sum of the weights so far is above a target.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool, with at least one weight above 0.
 * @param double target
 *   The target, from 0 to the sum of all weights.
 *
 * @return size_t
 *   The position of the entry in the pool.
 */
static size_t weighted_pool_find(const struct prng_weighted_pool *pool, double target) {
  double sum_so_far = 0.0;
  size_t last_drawable = 0;
  for (size_t i = 0; i < pool->entry_count; i++) {
    double weight = pool->weights[pool->entries[i]];
    sum_so_far += weight;
    if (sum_so_far > target) {
      return i;
    }
    if (weight > 0.0) {
      last_drawable = i;
    }
  }

  // The target is the sum itself for the smallest numbers of all: 0.6 times the smallest
  // double is that double again.
  return last_drawable;
}

/**
 * Draw an entry by its weight, and take it out of the pool: it changes places with the
 * first one, and the pool begins behind it then.
 *
 * @param struct prng_weighted_pool *pool
 *   The pool, with at least one weight above 0.
 * @param struct prng *prng
 *   The generator.
 */
static void weighted_pool_draw(struct prng_weighted_pool *pool, struct prng *prng) {
  double sum = weighted_pool_sum(pool);
  double uniform = prng_next_double(prng);
  double target = uniform * sum;
  size_t drawn = weighted_pool_find(pool, target);
  exchange_entries(pool->entries, 0, drawn);
  pool->entries++;
  pool->entry_count--;
}

/** {@inheritdoc} */
int prng_sample_weighted(struct prng *prng, const struct prng_weighted_pool *pool, size_t sample_size) {
  if (prng == NULL || pool == NULL || !weighted_pool_has_arrays(pool)) {
    return 1;
  }
  if (!weighted_pool_can_give(pool, sample_size)) {
    return 1;
  }
  struct prng_weighted_pool rest = *pool;
  for (size_t i = 0; i < sample_size; i++) {
    weighted_pool_draw(&rest, prng);
  }
  return 0;
}

/**
 * Exchange the bytes of two blocks.
 *
 * @param unsigned char *first
 *   One block.
 * @param unsigned char *second
 *   The other one, which doesn't overlap it.
 * @param size_t size
 *   Their size in bytes, at most SHUFFLE_BLOCK_SIZE.
 */
static void exchange_blocks(unsigned char *first, unsigned char *second, size_t size) {
  unsigned char held[SHUFFLE_BLOCK_SIZE];
  memcpy(held, first, size);
  memcpy(first, second, size);
  memcpy(second, held, size);
}

/**
 * Exchange two entries of any type, block by block.
 *
 * @param unsigned char *first
 *   One entry.
 * @param unsigned char *second
 *   The other one, which doesn't overlap it.
 * @param size_t item_size
 *   The size of an entry in bytes.
 */
static void exchange_items(unsigned char *first, unsigned char *second, size_t item_size) {
  size_t offset = 0;
  while (item_size - offset > SHUFFLE_BLOCK_SIZE) {
    exchange_blocks(first + offset, second + offset, SHUFFLE_BLOCK_SIZE);
    offset += SHUFFLE_BLOCK_SIZE;
  }
  exchange_blocks(first + offset, second + offset, item_size - offset);
}

/** {@inheritdoc} */
int prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size) {
  if (prng == NULL || items == NULL || item_size == 0) {
    return 1;
  }
  if (!is_array_possible(count, item_size)) {
    return 1;
  }

  // Each step draws the entry for the last place that is still open.
  unsigned char *bytes = items;
  for (size_t open_count = count; open_count > 1; open_count--) {
    size_t drawn = (size_t)prng_next_below(prng, open_count);
    unsigned char *drawn_item = bytes + drawn * item_size;
    unsigned char *last_item = bytes + (open_count - 1) * item_size;

    // memcpy() must not copy an entry onto itself.
    if (drawn_item != last_item) {
      exchange_items(drawn_item, last_item, item_size);
    }
  }
  return 0;
}

/** {@inheritdoc} */
uint64_t prng_child_seed(uint64_t seed, uint64_t index) {
  uint64_t step_count = index + 1;
  uint64_t added = step_count * splitmix64_golden;
  uint64_t state = seed + added;
  return splitmix64_mix(state);
}
