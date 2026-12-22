# Experimental Knights Corner compiler

This GCC 5.1.1 fork targets Intel Xeon Phi Knights Corner (KNC, k1om).
It adds native 512-bit FP64 and FP32 vector arithmetic and a subset of
IMCI intrinsics under `-mknc`. It is an experimental research compiler;
it is not a complete implementation of Intel's intrinsic interfaces or a
general guarantee that arbitrary generated code is KNC-compatible.

## What has been tested

The December 20, 2026 hardware regression passed tests for vector
arithmetic, register pressure and spills, stack alignment, unaligned and
page-boundary access, selected intrinsics, FMA, masked memory, scatter,
shuffles, and selected separate-file vector and scalar calls. Tests checked
instruction encodings in the inspected objects before running on KNC.
The checker does not inspect dynamic libraries and is not an exhaustive
instruction-set audit.

An out-of-tree FP64 FFTW build with `--enable-kcvi` and
`-O3 -mknc -ffp-contract=off -funroll-loops` passed selected FFTW numerical
checks on KNC, as well as deterministic forward/inverse and impulse checks
for eight 1D and 2D sizes. The latest compiler change has not been checked
against the complete randomized FFTW suite. FFTW itself and the earlier
memory-backed IMCI reference library are not included in this repository.

Some intrinsic tests produce AVX-512 ABI warnings under `-mknc`; they passed
the listed tests, but interoperability with independently built libraries
and the cause of these warnings require further investigation. Untested
intrinsics, optimization combinations, floating-point corner cases and
applications are not certified. The goal of four times scalar FFTW
performance across the benchmark sizes has not been achieved. Performance
depends on the selected FFTW plans; preliminary earlier measurements and
their qualifications are in [the baseline](gcc-knc-test/FFTW_PERFORMANCE_BASELINE.md).

## Build

The build requires an x86-64 Linux host, GCC build prerequisites, and an
Intel MPSS SDK with a KNC assembler, linker and sysroot. The tested SDK is
MPSS 3.8.6, and the tested host compiler is GCC 5. The SDK is not included.
The sysroot must have `usr/lib`; the script does not change the SDK.

Set the SDK path and, if necessary, the host compiler and runtime library
path. For example, adjust the paths for your installation:

```sh
export KNC_MPSS=/path/to/mpss/3.8.6
export KNC_HOST_CC=/path/to/gcc-5
export KNC_HOST_CXX=/path/to/g++-5
cd gcc-knc-test
./build_knc_public.sh
```

The default build and installation directories are `public-build` and
`public-install` inside `gcc-knc-test`. Set `KNC_BUILD_DIR`,
`KNC_INSTALL_DIR`, or `KNC_JOBS` before running the script to change them.
Rerunning resumes a configured build with matching source and install paths;
keep the SDK and host compiler settings consistent, or use a fresh build
directory. Use absolute paths for build and install directories. If your host
compiler needs a nonstandard runtime library, set `LD_LIBRARY_PATH` first.

## Run the hardware regressions

Set `KNC_REMOTE` to a login on a KNC card reachable using `scp` and `ssh`.
The script compiles, checks and copies the regression programs, then executes
them on the card. It leaves uniquely named binaries in the remote login
directory and saves local output in a `public-test-*` directory.

```sh
export KNC_REMOTE=user@knc-host
./test_knc_public.sh
```

The script uses the compiler installed by the build script. Set
`KNC_COMPILER` to an absolute compiler path to test another installation.
For optional FFTW checks, set `KNC_FFTW_BENCH` to an existing KNC FFTW
`tests/bench` executable before running the script. It should be linked so
that its FFTW dependencies are available on the card. The test runs selected
estimate-plan numerical checks; it is not a benchmark or the full FFTW suite.

The upstream README below this project's experimental notice is historical:
do not assume its AVX-512 example or instructions apply to KNC IMCI.
