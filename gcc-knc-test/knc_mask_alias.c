//*****************************************************************************
//* Name:        knc_mask_alias.c
//* Description: Check masked memory operations against scalar aliases.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 20,	2026	<GPT> Check KNC masked load and store memory ordering
//*****************************************************************************

#include <immintrin.h>
#include <stdio.h>

static double memory[16] __attribute__((aligned(64)));
static double input[8] __attribute__((aligned(64))) = {10, 11, 12, 13, 14, 15, 16, 17};
static double output[8] __attribute__((aligned(64)));

__attribute__((noinline))
static double CheckStore(double *address, __m512d vector)
{
double before;

	before = address[1];
	_mm512_mask_packstorelo_pd(address, 3, vector);
	return address[1] - before;
}

__attribute__((noinline))
static void CheckLoad(double *address, __m512d vector)
{
	address[1] = 42;
	vector = _mm512_mask_loadunpacklo_pd(vector, 3, address);
	_mm512_store_pd(output, vector);
}

int main(void)
{
__m512d vector;
double difference;

	memory[2] = 4;
	memory[3] = 5;
	vector = _mm512_load_pd(input);
	difference = CheckStore(memory + 2, vector);
	if (difference != 6 || memory[2] != 10 || memory[3] != 11)
	{
		printf("Masked store scalar-alias check failed\n");
		return 1;
	}
	CheckLoad(memory + 2, vector);
	if (output[0] != 10 || output[1] != 42)
	{
		printf("Masked load scalar-alias check failed\n");
		return 1;
	}
	printf("Masked memory scalar-alias checks passed\n");
	return 0;
}
