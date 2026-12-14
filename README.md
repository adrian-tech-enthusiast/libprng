## LibPRNG: A Small C Library for Reproducible Pseudo-Random Numbers.

`LibPRNG` gives simulations a pseudo-random generator with a fixed algorithm and
exact known answers, so the same output comes out on every machine and for any
number of threads. The generator is xoshiro256** (Blackman and Vigna, 2018),
seeded with SplitMix64 (Vigna, 2015), and the seeds of parallel streams derive
from one seed, so streams need no shared state.

### Key Features

- **Reproducible**: the same seed always gives the same stream; the known
  answers for seeds 0 and 42 pin the algorithm exactly (see API).
- **Parallel streams**: `prng_child_seed` derives the seed of stream `i` from
  one seed; any thread can compute it, so threads need no shared state.
- **Uniform draws**: doubles in [0, 1) and integers in [0, n) by rejection,
  never a biased modulo.
- **In-place reseeding**: `prng_seed` refills a generator without allocating.

### Prerequisites

Ensure you have a C compiler installed on your system, such as `gcc` or `clang`.

### Installation

To make sure you obtain the most updated stable version of the
[shared library](https://en.wikipedia.org/wiki/Library_(computing)#Shared_libraries)
(a .so in Unix/Linux), download it from its
[official GitHub repository](https://github.com/adrian-tech-enthusiast/libprng).

First, confirm the latest version available in its
[releases page](https://github.com/adrian-tech-enthusiast/libprng/releases). At
the time of this writing, the most current stable version is `1.0.0`, the first
release.

1. The following command will download the `1.0.0` release and save the shared
   library file at /usr/local/lib/libprng.so, which will make this library
   globally accessible to clients:

    ```bash
    sudo curl -L "https://github.com/adrian-tech-enthusiast/libprng/releases/download/v1.0.0/libprng.so" -o /usr/local/lib/libprng.so
    ```

2. Next, we need to tell the loader it is available for use, so let us update
   the cache, invoking the `ldconfig` utility, which configures the system's
   dynamic loader. This configuration ensures that the loader will find the
   newly published library:

    ```bash
    sudo ldconfig;
    ```

   That should create a link to our shared library and update the cache so it
   is available for immediate use. To verify you can run:

    ```bash
    ldconfig -p | grep prng
    ```

3. Copy the library header file (`prng.h`) to where it can be included in one
   of the C compiler's search paths. Typical locations are `/usr/include` and
   `/usr/local/include`:

    ```bash
    sudo curl -L "https://raw.githubusercontent.com/adrian-tech-enthusiast/libprng/v1.0.0/include/prng.h" -o /usr/local/include/prng.h;
    ```

   This allows the library header file to be included in your C project as
   follows:

    ```c
    #include <prng.h> /* LibPRNG functions */
    ```

   Without this `#include`, the compiler would complain about missing
   declarations for the functions LibPRNG provides.

4. Finally, in order to compile your code with the library, add the link flag
   to the library during the compilation of your C project:

    ```bash
    gcc -o my_program my_program.c -lprng
    ```

The release also attaches the static library `libprng.a`, built for the same
portable CPU target; link it directly if you prefer static linking:

```bash
gcc -o my_program my_program.c libprng.a
```

### Example Usage

##### A Generator, Its Draws, and a Derived Stream Seed

```c
#include <inttypes.h>
#include <prng.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    // A generator seeded with 42; any 64-bit seed works.
    struct prng *prng = prng_create(42);
    if (prng == NULL) {
        fprintf(stderr, "Failed to create the generator.\n");
        return EXIT_FAILURE;
    }

    // The raw 64-bit output, a double in [0, 1), and an integer in [0, 6).
    uint64_t raw = prng_next(prng);
    double uniform = prng_next_double(prng);
    uint64_t die_roll = prng_next_below(prng, 6);
    printf("raw output:    %" PRIx64 "\n", raw);
    printf("double:        %.17g\n", uniform);
    printf("die roll:      %" PRIu64 "\n", die_roll);

    prng_destroy(prng);

    // Any thread can derive the seed of its own stream from the same seed.
    uint64_t stream_seed = prng_child_seed(42, 1);
    printf("stream 1 seed: %" PRIx64 "\n", stream_seed);

    return EXIT_SUCCESS;
}
```

##### Compiling the Code

To compile your program, you might use a command like this, depending on your
setup:

```bash
gcc -o my_program my_program.c -lprng
```

Replace `my_program.c` with the name of your source file. Make sure that
libprng is correctly linked (see Installation).

### API

| Function | Description |
|---|---|
| `struct prng *prng_create(uint64_t seed)` | Creates a generator seeded with `seed`; NULL on failure. |
| `void prng_destroy(struct prng *prng)` | Frees a generator; NULL does nothing. |
| `void prng_seed(struct prng *prng, uint64_t seed)` | Refills an existing generator's state in place, allocating nothing; NULL does nothing. |
| `uint64_t prng_next(struct prng *prng)` | The next raw 64-bit output; 0 for a NULL generator. |
| `double prng_next_double(struct prng *prng)` | The next double in [0, 1), `(next >> 11) * 0x1.0p-53`; 0 for a NULL generator. |
| `uint64_t prng_next_below(struct prng *prng, uint64_t n)` | A uniform integer in [0, n) by rejection; 0 for a NULL generator or `n <= 1`, without consuming a draw. |
| `uint64_t prng_child_seed(uint64_t seed, uint64_t index)` | SplitMix64's output number `index` from `seed`, `mix(seed + (index + 1) * 0x9E3779B97F4A7C15)`: the seed of parallel stream `index`. |

The generator's state is public: `struct prng` holds `uint64_t
state[PRNG_STATE_WORDS]` (`PRNG_STATE_WORDS` is 4), as the reference code's
`s[]`. The state is filled with the first four SplitMix64 outputs of the seed.

The known answers: for seed 0, the first five raw outputs are
`99ec5f36cb75f2b4`, `bf6e1f784956452a`, `1a5f849d4933e6e0`, `6aa594f1262d2d2c`
and `bba5ad4a1f842e59`; for seed 42, they are `15780b2e0c2ec716`,
`6104d9866d113a7e`, `ae17533239e499a1`, `ecb8ad4703b360a1` and
`fde6dc7fe2ec5e64`.

### References

- David Blackman and Sebastiano Vigna, "xoshiro256\*\*" (2018). Reference code:
  <http://xoshiro.di.unimi.it/xoshiro256starstar.c>
- Sebastiano Vigna, "SplitMix64" (2015). Reference code:
  <http://xoshiro.di.unimi.it/splitmix64.c>

### Contributions

Contributions are what make the open-source community such an amazing place to learn, inspire, and create. Any
contributions you make are greatly appreciated.

1. Fork the Project
2. Create your Feature Branch (`git checkout -b feature/AmazingFeature`)
3. Commit your Changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the Branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

### License

This library is licensed under the `GNU General Public License v3.0` License. See the LICENSE file for details.

### Contact

Mr. Adrián Morelos - adrian.tech.enthusiast@gmail.com
