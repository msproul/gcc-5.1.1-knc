//*****************************************************************************
//* Name:        knc_abi_test.c
//* Description: Check vector arguments and returns across compiled files.
//* Limitations: All input and output vectors are aligned to 64 bytes.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added separately compiled FP64 and FP32 ABI test
//*	Dec 19,	2026	<GPT> Added nine-argument vector calling tests
//*	Dec 19,	2026	<GPT> Added scalar stack argument call
//*****************************************************************************

#include <stdio.h>
#include "knc_vector_abi.h"

static double gInputDoubleA[8] __attribute__((aligned(64))) =
	{1, 2, 3, 4, -1, -2, 0.5, 8};
static double gInputDoubleB[8] __attribute__((aligned(64))) =
	{2, 4, 1, 3, 2, -1, 1.5, 2};
static const double gExpected[8] = {3, 6, 4, 7, 1, -3, 2, 10};
static double gOutputDouble[8] __attribute__((aligned(64)));
static double gManyDouble[8] __attribute__((aligned(64)));
static float gInputFloatA[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, -1, -2, 0.5, 8, 1, 2, 3, 4, -1, -2, 0.5, 8};
static float gInputFloatB[16] __attribute__((aligned(64))) =
	{2, 4, 1, 3, 2, -1, 1.5, 2, 2, 4, 1, 3, 2, -1, 1.5, 2};
static float gOutputFloat[16] __attribute__((aligned(64)));
static float gManyFloat[16] __attribute__((aligned(64)));
static volatile long gScalarInput[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};

//*****************************************************************************
void KNC_ABICaller64(double *output, const double *inputA, const double *inputB)
{
__m512d vectorA;
__m512d vectorB;
__m512d result;

	vectorA	=	_mm512_load_pd(inputA);
	vectorB	=	_mm512_load_pd(inputB);
	result	=	KNC_ABIAdd64(vectorA, vectorB);
	_mm512_store_pd(output, result);
}

//*****************************************************************************
void KNC_ABICaller32(float *output, const float *inputA, const float *inputB)
{
__m512 vectorA;
__m512 vectorB;
__m512 result;

	vectorA	=	_mm512_load_ps(inputA);
	vectorB	=	_mm512_load_ps(inputB);
	result	=	KNC_ABIAdd32(vectorA, vectorB);
	_mm512_store_ps(output, result);
}

//*****************************************************************************
void KNC_ABIManyCaller64(double *output, const double *inputA, const double *inputB)
{
__m512d vectorA;
__m512d vectorB;
__m512d result;

	vectorA	=	_mm512_load_pd(inputA);
	vectorB	=	_mm512_load_pd(inputB);
	result	=	KNC_ABIMany64(vectorA, vectorB, vectorA, vectorB, vectorA,
							  vectorB, vectorA, vectorB, vectorA);
	_mm512_store_pd(output, result);
}

//*****************************************************************************
void KNC_ABIManyCaller32(float *output, const float *inputA, const float *inputB)
{
__m512 vectorA;
__m512 vectorB;
__m512 result;

	vectorA	=	_mm512_load_ps(inputA);
	vectorB	=	_mm512_load_ps(inputB);
	result	=	KNC_ABIMany32(vectorA, vectorB, vectorA, vectorB, vectorA,
							  vectorB, vectorA, vectorB, vectorA);
	_mm512_store_ps(output, result);
}

//*****************************************************************************
int main(void)
{
int index;
int failures;
long scalarResult;

	failures	=	0;
	KNC_ABICaller64(gOutputDouble, gInputDoubleA, gInputDoubleB);
	KNC_ABICaller32(gOutputFloat, gInputFloatA, gInputFloatB);
	KNC_ABIManyCaller64(gManyDouble, gInputDoubleA, gInputDoubleB);
	KNC_ABIManyCaller32(gManyFloat, gInputFloatA, gInputFloatB);
	scalarResult	=	KNC_ABIScalarMany(gScalarInput[0], gScalarInput[1], gScalarInput[2],
									 gScalarInput[3], gScalarInput[4], gScalarInput[5],
									 gScalarInput[6], gScalarInput[7], gScalarInput[8]);
	if (scalarResult != 285)
	{
		printf("scalar stack argument call failed: got %ld, expected 285\n", scalarResult);
		failures++;
	}
	for (index=0; index<16; index++)
	{
		if ((index < 8) && (gOutputDouble[index] != gExpected[index]))
		{
			printf("FP64 vector argument or return failed at lane %d\n", index);
			failures++;
		}
		if (gOutputFloat[index] != gExpected[index % 8])
		{
			printf("FP32 vector argument or return failed at lane %d\n", index);
			failures++;
		}
		if ((index < 8) && (gManyDouble[index] !=
			(5.0 * gInputDoubleA[index] - 4.0 * gInputDoubleB[index])))
		{
			printf("FP64 nine-argument call failed at lane %d\n", index);
			failures++;
		}
		if (gManyFloat[index] !=
			(5.0f * gInputFloatA[index] - 4.0f * gInputFloatB[index]))
		{
			printf("FP32 nine-argument call failed at lane %d\n", index);
			failures++;
		}
	}
	if (failures == 0)
	{
		printf("KNC separate-file vector and scalar argument tests passed\n");
	}
	return(failures != 0);
}
