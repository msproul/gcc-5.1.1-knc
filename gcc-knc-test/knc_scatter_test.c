//*****************************************************************************
//* Name:        knc_scatter_test.c
//* Description: Check signed-index FP64 and FP32 scatter fallback.
//* Limitations: Scatter destination elements are naturally aligned.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added KNC indexed scatter numerical regression
//*	Dec 19,	2026	<GPT> Check signed and byte-unaligned FP32 gathers
//*	Dec 19,	2026	<GPT> Check native gather scales and unaligned fallback
//*****************************************************************************

#include <stdio.h>
#include <string.h>
#include <immintrin.h>

static double gDoubleSource[8] __attribute__((aligned(64)));
static double gDoubleMemory[32] __attribute__((aligned(64)));
static float gFloatSource[16] __attribute__((aligned(64)));
static float gFloatMemory[48] __attribute__((aligned(64)));
static unsigned char gGatherBytes[96] __attribute__((aligned(64)));
static float gGatherStrided[48] __attribute__((aligned(64)));
static union { float value[16]; unsigned int bits[16]; } gGatherOutput __attribute__((aligned(64)));

void KNC_Scatter64(double *memory, const double *source);
void KNC_Scatter32(float *memory, const float *source);
void KNC_Gather32(const float *memory);
void KNC_GatherUnaligned(const unsigned char *memory);
void KNC_GatherUnaligned4(const unsigned char *memory);
void KNC_GatherStride32(const float *memory);

//*****************************************************************************
void KNC_Scatter64(double *memory, const double *source)
{
__m512i indices;
__m512d values;

	indices	=	_mm512_set_epi32(0, 0, 0, 0, 0, 0, 0, 0,
								 3, 2, 1, 0, -1, -2, -3, -4);
	values	=	_mm512_load_pd(source);
	_mm512_i32loscatter_pd(memory, indices, values, _MM_SCALE_8);
}

//*****************************************************************************
void KNC_Scatter32(float *memory, const float *source)
{
__m512i indices;
__m512 values;

	indices	=	_mm512_set_epi32(7, 6, 5, 4, 3, 2, 1, 0,
								 -1, -2, -3, -4, -5, -6, -7, -8);
	values	=	_mm512_load_ps(source);
	_mm512_i32scatter_ps(memory, indices, values, _MM_SCALE_4);
}

//*****************************************************************************
void KNC_Gather32(const float *memory)
{
__m512i indices;
__m512 values;

	indices	=	_mm512_set_epi32(7, 6, 5, 4, 3, 2, 1, 0,
								 -1, -2, -3, -4, -5, -6, -7, -8);
	values	=	_mm512_i32gather_ps(indices, memory, _MM_SCALE_4);
	_mm512_store_ps(gGatherOutput.value, values);
}

//*****************************************************************************
void KNC_GatherUnaligned(const unsigned char *memory)
{
__m512i indices;
__m512 values;

	indices	=	_mm512_set_epi32(28, 24, 20, 16, 12, 8, 4, 0,
								 -4, -8, -12, -16, -20, -24, -28, -32);
	values	=	_mm512_i32gather_ps(indices, memory, _MM_SCALE_1);
	_mm512_store_ps(gGatherOutput.value, values);
}

//*****************************************************************************
void KNC_GatherUnaligned4(const unsigned char *memory)
{
__m512i indices;
__m512 values;

	indices	=	_mm512_set_epi32(7, 6, 5, 4, 3, 2, 1, 0,
								 -1, -2, -3, -4, -5, -6, -7, -8);
	values	=	_mm512_i32gather_ps(indices, memory, _MM_SCALE_4);
	_mm512_store_ps(gGatherOutput.value, values);
}

//*****************************************************************************
void KNC_GatherStride32(const float *memory)
{
__m512i indices;
__m512 values;

	indices	=	_mm512_set_epi32(7, 6, 5, 4, 3, 2, 1, 0,
								 -1, -2, -3, -4, -5, -6, -7, -8);
	values	=	_mm512_i32gather_ps(indices, memory, _MM_SCALE_8);
	_mm512_store_ps(gGatherOutput.value, values);
}

//*****************************************************************************
int main(void)
{
int index;
int failures;
double expectedDouble;
float expectedFloat;
unsigned int bits;

	failures	=	0;
	for (index=0; index<16; index++)
	{
		gFloatSource[index]	=	(float)(100 + index);
		if (index < 8)
		{
			gDoubleSource[index]	=	(double)(100 + index);
		}
	}
	for (index=0; index<32; index++)
	{
		gDoubleMemory[index]	=	-1.0;
	}
	for (index=0; index<48; index++)
	{
		gFloatMemory[index]	=	-1.0f;
	}
	KNC_Scatter64(gDoubleMemory + 8, gDoubleSource);
	KNC_Scatter32(gFloatMemory + 16, gFloatSource);
	KNC_Gather32(gFloatMemory + 16);
	for (index=0; index<16; index++)
	{
		if (gGatherOutput.value[index] != gFloatSource[index])
		{
			printf("FP32 signed gather lane %d failed\n", index);
			failures++;
		}
		bits	=	(index == 0) ? 0x80000000U : 0x7fc00000U + index;
		memcpy(gGatherBytes + 1 + 4 * index, &bits, sizeof(bits));
	}
	KNC_GatherUnaligned(gGatherBytes + 33);
	for (index=0; index<16; index++)
	{
		bits	=	(index == 0) ? 0x80000000U : 0x7fc00000U + index;
		if (gGatherOutput.bits[index] != bits)
		{
			printf("FP32 unaligned gather lane %d failed\n", index);
			failures++;
		}
	}
	KNC_GatherUnaligned4(gGatherBytes + 33);
	for (index=0; index<16; index++)
	{
		bits	=	(index == 0) ? 0x80000000U : 0x7fc00000U + index;
		if (gGatherOutput.bits[index] != bits)
		{
			printf("FP32 scale-4 unaligned gather lane %d failed\n", index);
			failures++;
		}
	}
	for (index=0; index<48; index++)
	{
		gGatherStrided[index]	=	(float)(index + 10);
	}
	KNC_GatherStride32(gGatherStrided + 16);
	for (index=0; index<16; index++)
	{
		if (gGatherOutput.value[index] != gGatherStrided[index * 2])
		{
			printf("FP32 scale-8 gather lane %d failed\n", index);
			failures++;
		}
	}
	for (index=0; index<32; index++)
	{
		expectedDouble	=	-1.0;
		if ((index >= 4) && (index < 12))
		{
			expectedDouble	=	gDoubleSource[index - 4];
		}
		if (gDoubleMemory[index] != expectedDouble)
		{
			printf("FP64 scatter destination %d failed\n", index);
			failures++;
		}
	}
	for (index=0; index<48; index++)
	{
		expectedFloat	=	-1.0f;
		if ((index >= 8) && (index < 24))
		{
			expectedFloat	=	gFloatSource[index - 8];
		}
		if (gFloatMemory[index] != expectedFloat)
		{
			printf("FP32 scatter destination %d failed\n", index);
			failures++;
		}
	}
	if (failures == 0)
	{
		printf("KNC indexed scatter and FP32 gather regression passed\n");
	}
	return(failures != 0);
}
