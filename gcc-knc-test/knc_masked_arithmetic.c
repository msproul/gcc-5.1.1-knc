//*****************************************************************************
//* Name:        knc_masked_arithmetic.c
//* Description: Check KNC masked FP32 and FP64 addition and subtraction.
//* Limitations: Vector input and output arrays must be 64-byte aligned.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added masked arithmetic and lane merge regression
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

static double gDoubleSource[8] __attribute__((aligned(64)));
static double gDoubleA[8] __attribute__((aligned(64)));
static double gDoubleB[8] __attribute__((aligned(64)));
static double gDoubleOutput[3][8] __attribute__((aligned(64)));
static float gFloatSource[16] __attribute__((aligned(64)));
static float gFloatA[16] __attribute__((aligned(64)));
static float gFloatB[16] __attribute__((aligned(64)));
static float gFloatOutput[3][16] __attribute__((aligned(64)));
static const unsigned int gMasks[6] = {0, 0x55, 0xaa, 0xff, 0xaaaa, 0xffff};

void KNC_MaskedArithmetic64(double output[3][8], const double *source,
							const double *inputA, const double *inputB, unsigned int mask);
void KNC_MaskedArithmetic32(float output[3][16], const float *source,
							const float *inputA, const float *inputB, unsigned int mask);

//*****************************************************************************
void KNC_MaskedArithmetic64(double output[3][8], const double *source,
							const double *inputA, const double *inputB, unsigned int mask)
{
__m512d vectorSource;
__m512d vectorA;
__m512d vectorB;

	vectorSource	=	_mm512_load_pd(source);
	vectorA		=	_mm512_load_pd(inputA);
	vectorB		=	_mm512_load_pd(inputB);
	_mm512_store_pd(output[0], _mm512_mask_add_pd(vectorSource, mask, vectorA, vectorB));
	_mm512_store_pd(output[1], _mm512_mask_sub_pd(vectorSource, mask, vectorA, vectorB));
	_mm512_store_pd(output[2], _mm512_mask_subr_pd(vectorSource, mask, vectorA, vectorB));
}

//*****************************************************************************
void KNC_MaskedArithmetic32(float output[3][16], const float *source,
							const float *inputA, const float *inputB, unsigned int mask)
{
__m512 vectorSource;
__m512 vectorA;
__m512 vectorB;

	vectorSource	=	_mm512_load_ps(source);
	vectorA		=	_mm512_load_ps(inputA);
	vectorB		=	_mm512_load_ps(inputB);
	_mm512_store_ps(output[0], _mm512_mask_add_ps(vectorSource, mask, vectorA, vectorB));
	_mm512_store_ps(output[1], _mm512_mask_sub_ps(vectorSource, mask, vectorA, vectorB));
	_mm512_store_ps(output[2], _mm512_mask_subr_ps(vectorSource, mask, vectorA, vectorB));
}

//*****************************************************************************
int main(void)
{
int index;
int maskIndex;
int failures;
unsigned int mask;
double expectedAdd;
double expectedSub;
double expectedSubr;

	failures	=	0;
	for (index=0; index<16; index++)
	{
		gFloatSource[index]	=	(float)(100 + index);
		gFloatA[index]		=	(float)(index + 2);
		gFloatB[index]		=	(float)(5 - index);
		if (index < 8)
		{
			gDoubleSource[index]	=	(double)(100 + index);
			gDoubleA[index]		=	(double)(index + 2);
			gDoubleB[index]		=	(double)(5 - index);
		}
	}
	for (maskIndex=0; maskIndex<6; maskIndex++)
	{
		mask	=	gMasks[maskIndex];
		KNC_MaskedArithmetic64(gDoubleOutput, gDoubleSource, gDoubleA, gDoubleB, mask);
		KNC_MaskedArithmetic32(gFloatOutput, gFloatSource, gFloatA, gFloatB, mask);
		for (index=0; index<16; index++)
		{
			expectedAdd	=	(double)(100 + index);
			expectedSub	=	expectedAdd;
			expectedSubr	=	expectedAdd;
			if (mask & (1u << index))
			{
				expectedAdd		=	(double)((index + 2) + (5 - index));
				expectedSub		=	(double)((index + 2) - (5 - index));
				expectedSubr	=	-expectedSub;
			}
			if ((index < 8) && ((gDoubleOutput[0][index] != expectedAdd) ||
				(gDoubleOutput[1][index] != expectedSub) || (gDoubleOutput[2][index] != expectedSubr)))
			{
				printf("FP64 masked arithmetic mask %x lane %d failed\n", mask, index);
				failures++;
			}
			if ((gFloatOutput[0][index] != expectedAdd) || (gFloatOutput[1][index] != expectedSub) ||
				(gFloatOutput[2][index] != expectedSubr))
			{
				printf("FP32 masked arithmetic mask %x lane %d failed\n", mask, index);
				failures++;
			}
		}
	}
	if (failures == 0)
	{
		printf("KNC FP64 and FP32 masked arithmetic regression passed\n");
	}
	return(failures != 0);
}
