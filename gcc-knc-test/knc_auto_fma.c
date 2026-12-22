//*****************************************************************************
//* Name:        knc_auto_fma.c
//* Description: Check automatic KNC FP64 and FP32 fused vector expressions.
//* Limitations: Requires 64-byte aligned input and output vectors.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added automatic contraction and rounding regression
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

static double gDoubleA[8] __attribute__((aligned(64)));
static double gDoubleB[8] __attribute__((aligned(64)));
static double gDoubleC[8] __attribute__((aligned(64)));
static double gDoubleOutput[3][8] __attribute__((aligned(64)));
static float gFloatA[16] __attribute__((aligned(64)));
static float gFloatB[16] __attribute__((aligned(64)));
static float gFloatC[16] __attribute__((aligned(64)));
static float gFloatOutput[3][16] __attribute__((aligned(64)));

void KNC_AutoFMA64(double output[3][8], const double *inputA,
			   const double *inputB, const double *inputC);
void KNC_AutoFMA32(float output[3][16], const float *inputA,
			   const float *inputB, const float *inputC);

//*****************************************************************************
void KNC_AutoFMA64(double output[3][8], const double *inputA,
			   const double *inputB, const double *inputC)
{
__m512d vectorA;
__m512d vectorB;
__m512d vectorC;

	vectorA	=	_mm512_load_pd(inputA);
	vectorB	=	_mm512_load_pd(inputB);
	vectorC	=	_mm512_load_pd(inputC);
	_mm512_store_pd(output[0], (vectorA * vectorB + vectorC));
	_mm512_store_pd(output[1], (vectorA * vectorB - vectorC));
	_mm512_store_pd(output[2], (vectorC - vectorA * vectorB));
}

//*****************************************************************************
void KNC_AutoFMA32(float output[3][16], const float *inputA,
			   const float *inputB, const float *inputC)
{
__m512 vectorA;
__m512 vectorB;
__m512 vectorC;

	vectorA	=	_mm512_load_ps(inputA);
	vectorB	=	_mm512_load_ps(inputB);
	vectorC	=	_mm512_load_ps(inputC);
	_mm512_store_ps(output[0], (vectorA * vectorB + vectorC));
	_mm512_store_ps(output[1], (vectorA * vectorB - vectorC));
	_mm512_store_ps(output[2], (vectorC - vectorA * vectorB));
}

//*****************************************************************************
int main(void)
{
#ifdef _NO_CONTRACT_
const double expectedDouble = 0.0;
const float expectedFloat = 0.0f;
#else
const double expectedDouble = 0x1p-104;
const float expectedFloat = 0x1p-46f;
#endif
int index;
int failures;

	failures	=	0;
	for (index=0; index<16; index++)
	{
		if (index < 8)
		{
			gDoubleA[index]	=	2.0;
			gDoubleB[index]	=	3.0;
			gDoubleC[index]	=	5.0;
		}
		gFloatA[index]	=	2.0f;
		gFloatB[index]	=	3.0f;
		gFloatC[index]	=	5.0f;
	}
	KNC_AutoFMA64(gDoubleOutput, gDoubleA, gDoubleB, gDoubleC);
	KNC_AutoFMA32(gFloatOutput, gFloatA, gFloatB, gFloatC);
	for (index=0; index<16; index++)
	{
		if ((index < 8) && ((gDoubleOutput[0][index] != 11.0) ||
			(gDoubleOutput[1][index] != 1.0) || (gDoubleOutput[2][index] != -1.0)))
		{
			printf("FP64 fused arithmetic lane %d failed\n", index);
			failures++;
		}
		if ((gFloatOutput[0][index] != 11.0f) || (gFloatOutput[1][index] != 1.0f) ||
			(gFloatOutput[2][index] != -1.0f))
		{
			printf("FP32 fused arithmetic lane %d failed\n", index);
			failures++;
		}
	}
	for (index=0; index<16; index++)
	{
		if (index < 8)
		{
			gDoubleA[index]	=	0x1.0000000000001p0;
			gDoubleB[index]	=	0x1.0000000000001p0;
			gDoubleC[index]	=	-0x1.0000000000002p0;
		}
		gFloatA[index]	=	0x1.000002p0f;
		gFloatB[index]	=	0x1.000002p0f;
		gFloatC[index]	=	-0x1.000004p0f;
	}
	KNC_AutoFMA64(gDoubleOutput, gDoubleA, gDoubleB, gDoubleC);
	KNC_AutoFMA32(gFloatOutput, gFloatA, gFloatB, gFloatC);
	for (index=0; index<16; index++)
	{
		if ((index < 8) && (gDoubleOutput[0][index] != expectedDouble))
		{
			printf("FP64 fused rounding lane %d failed\n", index);
			failures++;
		}
		if (gFloatOutput[0][index] != expectedFloat)
		{
			printf("FP32 fused rounding lane %d failed\n", index);
			failures++;
		}
	}
	if (failures == 0)
	{
		printf("KNC FP64 and FP32 vector contraction regression passed\n");
	}
	return(failures != 0);
}
