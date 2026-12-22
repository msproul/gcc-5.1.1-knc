//*****************************************************************************
//* Name:        knc_intrinsic64.c
//* Description:  Numerical regression for aligned KNC FP64 vector arithmetic.
//* Limitations:  The vector kernel intentionally avoids calls and high pressure.
//*              All vector operands must be aligned to 64 bytes.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 18,	2026	<GPT> Created initial vector and scalar numerical regression
//*	Dec 19,	2026	<GPT> Test Intel-style KNC intrinsic operations
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

#if !defined(__KNC__) || defined(__AVX512F__) || defined(__AVX2__)
#error "This regression requires KNC without AVX512F or AVX2"
#endif

typedef __m512d KNCVectorDouble;

static double gInputA[8] __attribute__((aligned(64))) =
	{1.0, 2.0, 3.0, 4.0, -1.0, -2.0, 0.5, 8.0};
static double gInputB[8] __attribute__((aligned(64))) =
	{2.0, 4.0, 1.0, 3.0, 2.0, -1.0, 1.5, 2.0};
static double gInputC[8] __attribute__((aligned(64))) =
	{1.0, 2.0, 3.0, 4.0, 1.0, 2.0, 1.0, 4.0};
static double gOutput[8] __attribute__((aligned(64)));
static const double gExpected[8] =
	{4.0, 16.0, 1.0, 9.0, 0.0, 5.0, 1.5, 12.0};

void KNC_VectorChain(double *output, const double *inputA,
					 const double *inputB, const double *inputC);
double KNC_ScalarChain(double inputA, double inputB, double inputC);

//*****************************************************************************
void KNC_VectorChain(double *output, const double *inputA,
					 const double *inputB, const double *inputC)
{
KNCVectorDouble vectorA;
KNCVectorDouble vectorB;
KNCVectorDouble vectorC;
KNCVectorDouble vectorSum;
KNCVectorDouble vectorDifference;
KNCVectorDouble vectorResult;

	output	=	(double *)__builtin_assume_aligned(output, 64);
	inputA	=	(const double *)__builtin_assume_aligned(inputA, 64);
	inputB	=	(const double *)__builtin_assume_aligned(inputB, 64);
	inputC	=	(const double *)__builtin_assume_aligned(inputC, 64);
	vectorA	=	_mm512_load_pd(inputA);
	vectorB	=	_mm512_load_pd(inputB);
	vectorC	=	_mm512_load_pd(inputC);
	vectorSum	=	_mm512_add_pd(vectorA, vectorB);
	vectorDifference	=	_mm512_sub_pd(vectorSum, vectorC);
	vectorResult	=	_mm512_mul_pd(vectorDifference, vectorB);
	_mm512_store_pd(output, vectorResult);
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
	for (index=0; index<8; index++)
	{
		if (gOutput[index] != gExpected[index])
		{
			printf("vector lane %d: got %.17g, expected %.17g\n",
					index, gOutput[index], gExpected[index]);
			failures++;
		}
	}
	scalarA		=	3.0;
	scalarB		=	4.0;
	scalarC		=	2.0;
	scalarResult	=	KNC_ScalarChain(scalarA, scalarB, scalarC);
	if (scalarResult != 20.0)
	{
		printf("scalar: got %.17g, expected 20\n", scalarResult);
		failures++;
	}
	if (failures == 0)
	{
		printf("KNC FP64 intrinsic regression passed\n");
	}
	return(failures != 0);
}
