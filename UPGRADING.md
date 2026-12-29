# Upgrading libprng

What a program has to change for each new major version of libprng, with the newest first.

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
