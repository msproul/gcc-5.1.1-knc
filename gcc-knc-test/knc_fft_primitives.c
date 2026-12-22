//*****************************************************************************
//* Name:        knc_fft_primitives.c
//* Description: Check vector constants and FFT-style arithmetic on KNC.
//* Limitations: Vector input and output arrays must be 64-byte aligned.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added FP64 and FP32 FFT primitive regression
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

#if !defined(__KNC__) || defined(__AVX512F__) || defined(__AVX2__)
#error "This regression requires KNC without AVX512F or AVX2"
#endif

static double gDoubleInputA[8] __attribute__((aligned(64))) = {1, 2, 3, 4, 5, 6, 7, 8};
static double gDoubleInputB[8] __attribute__((aligned(64))) = {8, 7, 6, 5, 4, 3, 2, 1};
static float gFloatInputA[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, 5, 6, 7, 8, 1, 2, 3, 4, 5, 6, 7, 8};
static float gFloatInputB[16] __attribute__((aligned(64))) =
	{8, 7, 6, 5, 4, 3, 2, 1, 8, 7, 6, 5, 4, 3, 2, 1};
static double gDoubleOutput[4][8] __attribute__((aligned(64)));
static float gFloatOutput[4][16] __attribute__((aligned(64)));
static volatile double gDoubleValues[4] = {1.0, -2.0, 3.0, -4.0};
static volatile float gFloatValues[4] = {1.0f, -2.0f, 3.0f, -4.0f};

void KNC_FFTPrimitives64(double output[4][8], const double *inputA,
						 const double *inputB, double valueA, double valueB,
						 double valueC, double valueD);
void KNC_FFTPrimitives32(float output[4][16], const float *inputA,
						 const float *inputB, float valueA, float valueB,
						 float valueC, float valueD);

//*****************************************************************************
void KNC_FFTPrimitives64(double output[4][8], const double *inputA,
						 const double *inputB, double valueA, double valueB,
						 double valueC, double valueD)
{
__m512d vectorA;
__m512d vectorB;
__m512d sum;
__m512d difference;

	vectorA		=	_mm512_load_pd(inputA);
	vectorB		=	_mm512_load_pd(inputB);
	sum			=	_mm512_add_pd(vectorA, vectorB);
	difference	=	_mm512_subr_pd(vectorA, vectorB);
	_mm512_store_pd(output[0], _mm512_set1_pd(valueA));
	_mm512_store_pd(output[1], _mm512_setr4_pd(valueA, valueB, valueC, valueD));
	_mm512_store_pd(output[2], _mm512_setzero_pd());
	_mm512_store_pd(output[3], _mm512_add_pd(sum, _mm512_mul_pd(difference, vectorB)));
}

//*****************************************************************************
void KNC_FFTPrimitives32(float output[4][16], const float *inputA,
						 const float *inputB, float valueA, float valueB,
						 float valueC, float valueD)
{
__m512 vectorA;
__m512 vectorB;
__m512 sum;
__m512 difference;

	vectorA		=	_mm512_load_ps(inputA);
	vectorB		=	_mm512_load_ps(inputB);
	sum			=	_mm512_add_ps(vectorA, vectorB);
	difference	=	_mm512_subr_ps(vectorA, vectorB);
	_mm512_store_ps(output[0], _mm512_set1_ps(valueA));
	_mm512_store_ps(output[1], _mm512_setr4_ps(valueA, valueB, valueC, valueD));
	_mm512_store_ps(output[2], _mm512_setzero_ps());
	_mm512_store_ps(output[3], _mm512_add_ps(sum, _mm512_mul_ps(difference, vectorB)));
}

//*****************************************************************************
int main(void)
{
int index;
int failures;
double expected;

	failures	=	0;
	KNC_FFTPrimitives64(gDoubleOutput, gDoubleInputA, gDoubleInputB,
						gDoubleValues[0], gDoubleValues[1], gDoubleValues[2], gDoubleValues[3]);
	KNC_FFTPrimitives32(gFloatOutput, gFloatInputA, gFloatInputB,
						gFloatValues[0], gFloatValues[1], gFloatValues[2], gFloatValues[3]);
	for (index=0; index<16; index++)
	{
		if (index < 8)
		{
			expected	=	gDoubleInputA[index] + gDoubleInputB[index]
						+ (gDoubleInputB[index] - gDoubleInputA[index]) * gDoubleInputB[index];
			if ((gDoubleOutput[0][index] != gDoubleValues[0]) ||
				(gDoubleOutput[1][index] != gDoubleValues[index % 4]) ||
				(gDoubleOutput[2][index] != 0.0) || (gDoubleOutput[3][index] != expected))
			{
				printf("FP64 FFT primitive lane %d failed\n", index);
				failures++;
			}
		}
		expected	=	gFloatInputA[index] + gFloatInputB[index]
					+ (gFloatInputB[index] - gFloatInputA[index]) * gFloatInputB[index];
		if ((gFloatOutput[0][index] != gFloatValues[0]) ||
			(gFloatOutput[1][index] != gFloatValues[index % 4]) ||
			(gFloatOutput[2][index] != 0.0f) || (gFloatOutput[3][index] != expected))
		{
			printf("FP32 FFT primitive lane %d failed\n", index);
			failures++;
		}
	}
	if (failures == 0)
	{
		printf("KNC FP64 and FP32 FFT primitive regression passed\n");
	}
	return(failures != 0);
}
