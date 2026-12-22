//*****************************************************************************
//* Name:        knc_pack_bench.c
//* Description: Compare contiguous KNC masked and aligned vector transfers.
//* Limitations: Inputs and outputs do not overlap.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 20,	2026	<GPT> Compare contiguous FFTW-style vector transfers
//*	Dec 20,	2026	<GPT> Compare 16-byte aligned contiguous transfers
//*****************************************************************************

#include <immintrin.h>
#include <stdio.h>
#include <time.h>

static double source[32] __attribute__((aligned(64)));
static double destination[32] __attribute__((aligned(64)));

__attribute__((noinline))
static void MaskedTransfer(double *output, const double *input)
{
__m512d vector;

	vector = _mm512_setzero_pd();
	vector = _mm512_mask_loadunpacklo_pd(vector, 0x03, input);
	vector = _mm512_mask_loadunpacklo_pd(vector, 0x0c, input + 2);
	vector = _mm512_mask_loadunpacklo_pd(vector, 0x30, input + 4);
	vector = _mm512_mask_loadunpacklo_pd(vector, 0xc0, input + 6);
	_mm512_mask_packstorelo_pd(output, 0x03, vector);
	_mm512_mask_packstorelo_pd(output + 2, 0x0c, vector);
	_mm512_mask_packstorelo_pd(output + 4, 0x30, vector);
	_mm512_mask_packstorelo_pd(output + 6, 0xc0, vector);
}

__attribute__((noinline))
static void AlignedTransfer(double *output, const double *input)
{
__m512d vector;

	vector = _mm512_load_pd(input);
	_mm512_store_pd(output, vector);
}

__attribute__((noinline))
static void UnalignedTransfer(double *output, const double *input)
{
__m512d vector;

	__asm__ __volatile__ (
		"vloadunpacklpd {(%[in]), %[value]|%[value], [%[in]]}\n\t"
		"vloadunpackhpd {64(%[in]), %[value]|%[value], [%[in]+64]}\n\t"
		"vpackstorelpd {%[value], (%[out])|[%[out]], %[value]}\n\t"
		"vpackstorehpd {%[value], 64(%[out])|[%[out]+64], %[value]}"
		: [value] "=&v" (vector)
		: [in] "r" (input), [out] "r" (output) : "memory");
}

static int CheckTransfer(void (*transfer)(double *, const double *), int offset)
{
int index;

	for (index=0; index<32; index++)
		destination[index] = -1;
	transfer(destination + offset, source + offset);
	transfer(destination + offset + 8, source + offset + 8);
	for (index=0; index<32; index++)
	{
		if (destination[index] !=
			((index >= offset && index < offset + 16) ? source[index] : -1))
		{
			printf("Transfer mismatch at lane %d\n", index);
			return 1;
		}
	}
	return 0;
}

static int TimeTransfer(const char *name, void (*transfer)(double *, const double *), int offset)
{
struct timespec start;
struct timespec finish;
double elapsed;
int iteration;
int sample;
const int count = 2000000;

	for (sample=0; sample<3; sample++)
	{
		if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
			return 1;
		for (iteration=0; iteration<count; iteration++)
		{
			transfer(destination + offset + ((iteration & 1) * 8),
					 source + offset + ((iteration & 1) * 8));
			__asm__ __volatile__ ("" : : : "memory");
		}
		if (clock_gettime(CLOCK_MONOTONIC, &finish) != 0)
			return 1;
		elapsed = (finish.tv_sec - start.tv_sec)
			+ (finish.tv_nsec - start.tv_nsec) * 1e-9;
		printf("%s sample %d: %.3f ns per transfer\n",
			   name, sample + 1, elapsed * 1e9 / count);
	}
	return CheckTransfer(transfer, offset);
}

int main(void)
{
int index;

	for (index=0; index<32; index++)
		source[index] = index * 1.25 - 3;
	if (CheckTransfer(MaskedTransfer, 0) || CheckTransfer(AlignedTransfer, 0) ||
		CheckTransfer(MaskedTransfer, 2) || CheckTransfer(UnalignedTransfer, 2))
		return 1;
	if (TimeTransfer("Masked unpack/pack, aligned", MaskedTransfer, 0) ||
		TimeTransfer("Aligned load/store", AlignedTransfer, 0) ||
		TimeTransfer("Masked unpack/pack, offset 16", MaskedTransfer, 2) ||
		TimeTransfer("Low/high unpack/pack, offset 16", UnalignedTransfer, 2))
		return 1;
	printf("Contiguous transfer checks passed\n");
	return 0;
}
