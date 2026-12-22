//*****************************************************************************
//* Name:        knc_scatter64_extra.c
//* Description: Check repeated indices and byte-unaligned FP64 scatter.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added native FP64 scatter edge cases
//*****************************************************************************

#include <immintrin.h>
#include <stdio.h>
#include <string.h>

static double values[8] __attribute__((aligned(64))) = {1, 2, 3, 4, 5, 6, 7, 8};
static unsigned char storage[128] __attribute__((aligned(64)));

int main(void)
{
__m512i indices;
__m512d vector;
double result;
int index;

	vector = _mm512_load_pd(values);
	indices = _mm512_set_epi32(0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 1, 0, 3, 2, 1, 0);
	memset(storage, 0, sizeof(storage));
	_mm512_i32loscatter_pd(storage, indices, vector, 8);
	for (index=0; index<4; index++)
	{
		memcpy(&result, storage + index * 8, sizeof(result));
		if (result != values[index + 4])
		{
			printf("Repeated FP64 scatter index %d failed\n", index);
			return 1;
		}
	}
	memset(storage, 0, sizeof(storage));
	_mm512_i32loscatter_pd(storage + 1, indices, vector, 8);
	for (index=0; index<4; index++)
	{
		memcpy(&result, storage + 1 + index * 8, sizeof(result));
		if (result != values[index + 4])
		{
			printf("Unaligned FP64 scatter index %d failed\n", index);
			return 1;
		}
	}
	printf("FP64 repeated-index and unaligned scatter passed\n");
	return 0;
}
