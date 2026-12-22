//*****************************************************************************
//* Name:        knc_intrinsic32.c
//* Description: Test aligned native KNC FP32 vector arithmetic and scalar code.
//* Limitations: Vector input and output pointers must be 64-byte aligned.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added initial KNC FP32 vector numerical regression
//*	Dec 19,	2026	<GPT> Test Intel-style KNC intrinsic operations
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

#if !defined(__KNC__) || defined(__AVX512F__) || defined(__AVX2__)
#error "This regression requires KNC without AVX512F or AVX2"
#endif

typedef __m512 KNCVectorFloat;

static float gInputA[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, -1, -2, 0.5, 8, 1, 2, 3, 4, -1, -2, 0.5, 8};
static float gInputB[16] __attribute__((aligned(64))) =
	{2, 4, 1, 3, 2, -1, 1.5, 2, 2, 4, 1, 3, 2, -1, 1.5, 2};
static float gInputC[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, 1, 2, 1, 4, 1, 2, 3, 4, 1, 2, 1, 4};
static float gOutput[16] __attribute__((aligned(64)));
static const float gExpected[8] = {4, 16, 1, 9, 0, 5, 1.5, 12};

void KNC_VectorChain(float *output, const float *inputA,
					 const float *inputB, const float *inputC);
double KNC_ScalarChain(double inputA, double inputB, double inputC);

//*****************************************************************************
void KNC_VectorChain(float *output, const float *inputA,
					 const float *inputB, const float *inputC)
{
KNCVectorFloat vectorA;
KNCVectorFloat vectorB;
KNCVectorFloat vectorC;
KNCVectorFloat vectorSum;
KNCVectorFloat vectorDifference;
KNCVectorFloat vectorResult;

	output	=	(float *)__builtin_assume_aligned(output, 64);
	inputA	=	(const float *)__builtin_assume_aligned(inputA, 64);
	inputB	=	(const float *)__builtin_assume_aligned(inputB, 64);
	inputC	=	(const float *)__builtin_assume_aligned(inputC, 64);
	vectorA	=	_mm512_load_ps(inputA);
	vectorB	=	_mm512_load_ps(inputB);
	vectorC	=	_mm512_load_ps(inputC);
	vectorSum	=	_mm512_add_ps(vectorA, vectorB);
	vectorDifference	=	_mm512_sub_ps(vectorSum, vectorC);
	vectorResult	=	_mm512_mul_ps(vectorDifference, vectorB);
	_mm512_store_ps(output, vectorResult);
}

//*****************************************************************************
double KNC_ScalarChain(double inputA, double inputB, double inputC)
{
double result;

	result	=	(inputA + inputB - inputC) * inputB;
	return(result);
}

//*****************************************************************************
int main(void)
{
int index;
int failures;
volatile double scalarA;
volatile double scalarB;
volatile double scalarC;
double scalarResult;

	failures	=	0;
	KNC_VectorChain(gOutput, gInputA, gInputB, gInputC);
	for (index=0; index<16; index++)
	{
		if (gOutput[index] != gExpected[index % 8])
		{
			printf("FP32 lane %d: got %.9g, expected %.9g\n",
					index, (double)gOutput[index], (double)gExpected[index % 8]);
			failures++;
		}
	}
	scalarA	=	3.0;
	scalarB	=	4.0;
	scalarC	=	2.0;
	scalarResult	=	KNC_ScalarChain(scalarA, scalarB, scalarC);
	if (scalarResult != 20.0)
	{
		printf("scalar result failed\n");
		failures++;
	}
	if (failures == 0)
	{
		printf("KNC FP32 intrinsic regression passed\n");
	}
	return(failures != 0);
}
