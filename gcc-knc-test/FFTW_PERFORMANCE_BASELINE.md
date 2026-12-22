# Xeon Phi FFTW performance comparison

December 19, 2026. Results supplied by Mark for future comparisons and
the eventual research paper. All performance measurements are MFLOPS.

| FFT size | Scalar KNC | Old IMCI | New compiler | Improvement | Speedup |
|---|---:|---:|---:|---:|---:|
| 1024 | 303.9 | 27.2 | 235.8 | 767% | 8.67x |
| 4096 | 262.0 | 20.5 | 235.1 | 1049% | 11.49x |
| 65536 | 196.9 | 19.6 | 93.5 | 378% | 4.78x |
| 1048576 | 145.6 | 20.4 | 89.1 | 336% | 4.36x |
| 256x256 | 184.6 | 17.7 | 43.3 | 144% | 2.44x |
| 512x512 | 176.6 | 18.5 | 48.3 | 161% | 2.61x |
| 1024x1024 | 185.3 | 19.0 | 47.6 | 150% | 2.50x |
| 2048x2048 | 166.2 | 18.1 | 44.3 | 145% | 2.45x |

Improvement and speedup are relative to the old memory-backed IMCI
library. Calculations use the original, unrounded benchmark measurements.
The minimum improvement is 144% (2.44x), and the maximum is 1049% (11.49x).

The modified compiler substantially outperforms the original IMCI library
but has not yet surpassed the original scalar KNC build. The next objective
is to exceed scalar KNC performance for all eight FFT benchmark sizes.
Single-thread performance is the benchmark for this work.

These results are preliminary. Equivalent compiler optimization flags and
FFTW planner settings must be confirmed before publication. Preserve the
original benchmark logs and build configurations when they are available;
the rounded values in this table are not a substitute for those records.
