# Upgrading libprng

What a program has to change for each new major version of libprng, with the newest first.

## From version 3 to version 4

The same seed gives the same numbers as before, and the same samples. **A shuffle gives another
order than before:** it is a sample of all entries now, and starts at the first entry. The compiler
can't report that, so compare what your program keeps, such as a result that depends on an order.

| `prng_shuffle()` with ten entries from 0 to 9, for the seed 42 | |
|---|---|
| Version 3 | 7, 3, 8, 9, 5, 6, 4, 1, 0, 2 |
| Version 4 | 2, 1, 3, 7, 8, 9, 4, 0, 6, 5 |

**Look at each comparison with 1 first.** A function that refused a call gave 1 for every reason.
Now it says which one it was, so `status == 1` finds only some of the refusals. A comparison with 0
is still right, because `PRNG_OK` is 0.

| Version 3 | Version 4 |
|---|---|
| `if (prng_sample(prng, pool, 10, 5) != 0)` | `if (prng_sample(&prng, pool, 10, 5) != PRNG_OK)`, and the same for the other functions |
| `struct prng *prng = prng_create(seed);`, the look at `NULL`, and `prng_destroy(prng);` | `struct prng prng = prng_start(seed);`, and `&prng` in each call; the compiler reports the old functions |
| `prng_seed(prng, seed);` | `prng = prng_start(seed);`; the compiler reports the old function |
| `-lprng -lallocator` | `-lprng`: the library needs no memory, and so no liballocator |

These are shorter now. The old way works too, and gives the same numbers:

| Version 3 | Version 4 |
|---|---|
| `prng_shuffle(prng, order, count, sizeof(order[0]))` | `prng_shuffle_sizes(&prng, order, count)`, and `prng_shuffle_doubles()` |
| a pool filled with 0, 1, 2 and so on, and `prng_sample()` | `prng_sample_places(&prng, place_count, places, sample_size)` |
| the same pool with weights, and `prng_sample_weighted()` | `prng_sample_weighted_places(&prng, weights, weight_count, places, sample_size)` |
| `prng_child_seed(seed, index)`, and a generator with that seed | `prng_start_stream(seed, index)` |
| a function of your own around `prng_next_double()`, for another library | `prng_uniform`, as it is |
| a loop with `minimum + prng_next_double(prng) * (maximum - minimum)` | `prng_fill_between(prng_uniform, &prng, minimum, maximum, values, count)` |

A generator before and after:

```diff
-struct prng *prng = prng_create(42);
-if (prng == NULL) {
-  return EXIT_FAILURE;
-}
-double number = prng_next_double(prng);
-prng_destroy(prng);
+struct prng prng = prng_start(42);
+double number = prng_next_double(&prng);
```

**A copy of a generator gives the same numbers again.** A function that draws takes a pointer to
the generator, and not the generator itself. One that nobody has started, with only zeros in it,
gives no number, as `NULL` did.

The library has two headers now. Install both of them.

The file of the library has its main version in its name now: `libprng.so.4`, with `libprng.so` as
a link to it. The README has both commands. A program that is linked again looks for
`libprng.so.4` then, and never starts with another main version.

## From version 2 to version 3

The same seed gives the same numbers as before, and the same samples and orders.

| Version 2 | Version 3 |
|---|---|
| A generator could stand on the stack, and its state was public | `prng_create()` makes every generator; the compiler reports each other use |
| `prng_sample_weighted(prng, weights, pool, pool_size, sample_size)` | `prng_sample_weighted(prng, &pool, sample_size)`; the compiler reports each old call |
| An entry that isn't an index into the weights read behind them | The call returns 1 |
| A count that no array can have, such as `(size_t)-1`, was accepted | The call returns 1 |
| `prng_next_below()` gave 0 without a generator and for a limit of 0 | It gives `PRNG_NO_NUMBER`, which is larger than every draw |
| `prng_next_double()` gave 0 without a generator | It gives `NAN` |
| `prng_seed()` returned nothing | It returns 0, or 1 without a generator; old calls still compile |
| `PRNG_STATE_WORDS` was in the header | It isn't any more; the compiler reports each use |

A draw by weight before and after:

```diff
-int status = prng_sample_weighted(prng, weights, entries, 4, 2);
+struct prng_weighted_pool pool = {
+  .weights = weights,
+  .weight_count = 4,
+  .entries = entries,
+  .entry_count = 4,
+};
+int status = prng_sample_weighted(prng, &pool, 2);
```
