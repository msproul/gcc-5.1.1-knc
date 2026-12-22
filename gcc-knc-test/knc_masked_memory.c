//*****************************************************************************
//* Name:        knc_masked_memory.c
//* Description: Check KNC masked low unpack and pack instructions.
//* Limitations: Input and output addresses must be element-aligned.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added masked FP32 and FP64 unpack and pack tests
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

static double gDoubleMemory[24] __attribute__((aligned(64)));
static double gDoubleSource[8] __attribute__((aligned(64)));
static double gDoubleOutput[8] __attribute__((aligned(64)));
static float gFloatMemory[48] __attribute__((aligned(64)));
static float gFloatSource[16] __attribute__((aligned(64)));
static float gFloatOutput[16] __attribute__((aligned(64)));
static const unsigned int gMasks[4] = {0, 0xff, 0xaaaa, 0xffff};
static const int gDoubleOffsets[3] = {0, 1, 7};
static const int gFloatOffsets[3] = {0, 1, 15};

void KNC_MaskedLoad64(double *output, const double *source, const double *memory, unsigned int mask);
void KNC_MaskedLoad32(float *output, const float *source, const float *memory, unsigned int mask);
void KNC_MaskedStore64(double *memory, const double *source, unsigned int mask);
void KNC_MaskedStore32(float *memory, const float *source, unsigned int mask);

//*****************************************************************************
void KNC_MaskedLoad64(double *output, const double *source, const double *memory, unsigned int mask)
{
__m512d result;

	result	=	_mm512_mask_loadunpacklo_pd(_mm512_load_pd(source), mask, memory);
	_mm512_store_pd(output, result);
}

//*****************************************************************************
void KNC_MaskedLoad32(float *output, const float *source, const float *memory, unsigned int mask)
{
__m512 result;

	result	=	_mm512_mask_loadunpacklo_ps(_mm512_load_ps(source), mask, memory);
	_mm512_store_ps(output, result);
}

//*****************************************************************************
void KNC_MaskedStore64(double *memory, const double *source, unsigned int mask)
{
	_mm512_mask_packstorelo_pd(memory, mask, _mm512_load_pd(source));
}

//*****************************************************************************
void KNC_MaskedStore32(float *memory, const float *source, unsigned int mask)
{
	_mm512_mask_packstorelo_ps(memory, mask, _mm512_load_ps(source));
}

//*****************************************************************************
int main(void)
{
int maskIndex;
int offsetIndex;
int index;
int lane;
int used;
int failures;
int doubleOffset;
int floatOffset;
unsigned int mask;
double expectedDouble;
float expectedFloat;

	failures	=	0;
	for (lane=0; lane<16; lane++)
	{
		gFloatSource[lane]	=	(float)(100 + lane);
		if (lane < 8)
		{
			gDoubleSource[lane]	=	(double)(100 + lane);
		}
	}
	for (maskIndex=0; maskIndex<4; maskIndex++)
	{
		mask	=	gMasks[maskIndex];
		for (offsetIndex=0; offsetIndex<3; offsetIndex++)
		{
			doubleOffset	=	gDoubleOffsets[offsetIndex];
			floatOffset		=	gFloatOffsets[offsetIndex];
			for (index=0; index<24; index++)
			{
				gDoubleMemory[index]	=	(double)(1000 + index);
			}
			for (index=0; index<48; index++)
			{
				gFloatMemory[index]	=	(float)(1000 + index);
			}
			KNC_MaskedLoad64(gDoubleOutput, gDoubleSource, gDoubleMemory + doubleOffset, mask);
			KNC_MaskedLoad32(gFloatOutput, gFloatSource, gFloatMemory + floatOffset, mask);
			used	=	0;
			for (lane=0; lane<8; lane++)
			{
				expectedDouble	=	gDoubleSource[lane];
				if ((mask & (1u << lane)) && (used < 8 - doubleOffset))
				{
					expectedDouble	=	gDoubleMemory[doubleOffset + used];
					used++;
				}
				if (gDoubleOutput[lane] != expectedDouble)
				{
					printf("FP64 masked load %d/%d lane %d failed\n", maskIndex, offsetIndex, lane);
					failures++;
				}
			}
			used	=	0;
			for (lane=0; lane<16; lane++)
			{
				expectedFloat	=	gFloatSource[lane];
				if ((mask & (1u << lane)) && (used < 16 - floatOffset))
				{
					expectedFloat	=	gFloatMemory[floatOffset + used];
					used++;
				}
				if (gFloatOutput[lane] != expectedFloat)
				{
					printf("FP32 masked load %d/%d lane %d failed\n", maskIndex, offsetIndex, lane);
					failures++;
				}
			}
			for (index=0; index<24; index++)
			{
				gDoubleMemory[index]	=	-1.0;
			}
			for (index=0; index<48; index++)
			{
				gFloatMemory[index]	=	-1.0f;
			}
			KNC_MaskedStore64(gDoubleMemory + doubleOffset, gDoubleSource, mask);
			KNC_MaskedStore32(gFloatMemory + floatOffset, gFloatSource, mask);
			used	=	0;
			for (lane=0; lane<8; lane++)
			{
				if ((mask & (1u << lane)) && (used < 8 - doubleOffset))
				{
					if (gDoubleMemory[doubleOffset + used] != gDoubleSource[lane])
					{
						failures++;
					}
					used++;
				}
			}
			for (index=0; index<24; index++)
			{
				if (((index < doubleOffset) || (index >= doubleOffset + used)) &&
					(gDoubleMemory[index] != -1.0))
				{
					failures++;
				}
			}
			used	=	0;
			for (lane=0; lane<16; lane++)
			{
				if ((mask & (1u << lane)) && (used < 16 - floatOffset))
				{
					if (gFloatMemory[floatOffset + used] != gFloatSource[lane])
					{
						failures++;
					}
					used++;
				}
			}
			for (index=0; index<48; index++)
			{
				if (((index < floatOffset) || (index >= floatOffset + used)) &&
					(gFloatMemory[index] != -1.0f))
				{
					failures++;
				}
			}
		}
	}
	if (failures == 0)
	{
		printf("KNC FP64 and FP32 masked unpack and pack regression passed\n");
	}
	else
	{
		printf("KNC masked unpack and pack failures: %d\n", failures);
	}
	return(failures != 0);
}
