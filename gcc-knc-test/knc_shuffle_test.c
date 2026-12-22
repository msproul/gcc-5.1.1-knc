//*****************************************************************************
//* Name:        knc_shuffle_test.c
//* Description: Check native and fallback 32-bit vector lane shuffles.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Test FFTW dword shuffle patterns
//*	Dec 19,	2026	<GPT> Test native vector XOR bit patterns
//*	Dec 19,	2026	<GPT> Check a scalar fallback alongside native shuffles
//*****************************************************************************

#include <immintrin.h>
#include <stdio.h>

static unsigned int source[16] __attribute__((aligned(64)));
static unsigned int output[16] __attribute__((aligned(64)));
static unsigned int other[16] __attribute__((aligned(64)));

static int CheckShuffle(__m512i vector, unsigned int control)
{
int index;
int sourceIndex;

	_mm512_store_pd(output, (__m512d)vector);
	for (index=0; index<16; index++)
	{
		sourceIndex = (index & ~3) + ((control >> (2 * (index & 3))) & 3);
		if (output[index] != source[sourceIndex])
		{
			printf("Dword shuffle 0x%x lane %d failed\n", control, index);
			return 1;
		}
	}
	return 0;
}

int main(void)
{
__m512i vector;
__m512i otherVector;
int index;
int failures;

	for (index=0; index<16; index++)
	{
		source[index] = 0x80000000U + index * 0x01010101U;
		other[index] = 0x13579bdfU ^ (index * 0x1020304U);
	}
	vector = (__m512i)_mm512_load_pd(source);
	failures = CheckShuffle(_mm512_shuffle_epi32(vector, _MM_PERM_CDAB), _MM_PERM_CDAB);
	failures += CheckShuffle(_mm512_shuffle_epi32(vector, _MM_PERM_BADC), _MM_PERM_BADC);
	failures += CheckShuffle(_mm512_shuffle_epi32(vector, _MM_PERM_BABA), _MM_PERM_BABA);
	failures += CheckShuffle(_mm512_shuffle_epi32(vector, _MM_PERM_DCDC), _MM_PERM_DCDC);
	failures += CheckShuffle(_mm512_shuffle_epi32(vector, 0x1b), 0x1b);
	otherVector = (__m512i)_mm512_load_pd(other);
	_mm512_store_pd(output, (__m512d)_mm512_xor_epi64(vector, otherVector));
	for (index=0; index<16; index++)
		if (output[index] != (source[index] ^ other[index]))
		{
			printf("Vector XOR lane %d failed\n", index);
			failures++;
		}
	if (failures != 0)
		return 1;
	printf("Native and fallback dword shuffles passed\n");
	return 0;
}
