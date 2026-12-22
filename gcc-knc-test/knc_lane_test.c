//*****************************************************************************
//* Name:        knc_lane_test.c
//* Description: Check KNC bitwise XOR, integer shuffle and FP swizzle.
//* Limitations: The input and output vectors are aligned to 64 bytes.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added FFTW-style lane and sign-bit regression
//*	Dec 19,	2026	<GPT> Check every native swizzle with exact bit patterns
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

static double gDoubleInput[8] __attribute__((aligned(64))) = {1, 2, 3, 4, 5, 6, 7, 8};
static double gDoubleSigns[8] __attribute__((aligned(64))) = {-0.0, 0.0, -0.0, 0.0, -0.0, 0.0, -0.0, 0.0};
static double gDoubleOutput[4][8] __attribute__((aligned(64)));
static float gFloatInput[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
static float gFloatSigns[16] __attribute__((aligned(64))) =
	{-0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f,
	 -0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f};
static float gFloatOutput[3][16] __attribute__((aligned(64)));
static union { double value[8]; unsigned long long bits[8]; } gSwizzleInput64 __attribute__((aligned(64)));
static union { double value[8]; unsigned long long bits[8]; } gSwizzleOutput64[7] __attribute__((aligned(64)));
static union { float value[16]; unsigned int bits[16]; } gSwizzleInput32 __attribute__((aligned(64)));
static union { float value[16]; unsigned int bits[16]; } gSwizzleOutput32[7] __attribute__((aligned(64)));
static const int gSwizzleLane[7][4] =
{
	{1, 0, 3, 2}, {2, 3, 0, 1}, {0, 0, 0, 0}, {1, 1, 1, 1},
	{2, 2, 2, 2}, {3, 3, 3, 3}, {1, 2, 0, 3}
};

void KNC_Lanes64(double output[4][8], const double *input, const double *signs);
void KNC_Lanes32(float output[3][16], const float *input, const float *signs);

//*****************************************************************************
void KNC_Lanes64(double output[4][8], const double *input, const double *signs)
{
__m512d vectorInput;
__m512d vectorSigns;

	vectorInput	=	_mm512_load_pd(input);
	vectorSigns	=	_mm512_load_pd(signs);
	_mm512_store_pd(output[0], (__m512d)_mm512_shuffle_epi32((__m512i)vectorInput, _MM_PERM_BADC));
	_mm512_store_pd(output[1], (__m512d)_mm512_xor_epi64((__m512i)vectorInput, (__m512i)vectorSigns));
	_mm512_store_pd(output[2], _mm512_swizzle_pd(vectorInput, _MM_SWIZ_REG_CDAB));
	_mm512_store_pd(output[3], _mm512_swizzle_pd(vectorInput, _MM_SWIZ_REG_BADC));
}

//*****************************************************************************
void KNC_Lanes32(float output[3][16], const float *input, const float *signs)
{
__m512 vectorInput;
__m512 vectorSigns;

	vectorInput	=	_mm512_load_ps(input);
	vectorSigns	=	_mm512_load_ps(signs);
	_mm512_store_ps(output[0], (__m512)_mm512_shuffle_epi32((__m512i)vectorInput, _MM_PERM_CDAB));
	_mm512_store_ps(output[1], (__m512)_mm512_xor_epi32((__m512i)vectorInput, (__m512i)vectorSigns));
	_mm512_store_ps(output[2], _mm512_swizzle_ps(vectorInput, _MM_SWIZ_REG_CDAB));
}

//*****************************************************************************
void KNC_AllSwizzles(void)
{
__m512d vector64;
__m512 vector32;

	vector64	=	_mm512_load_pd(gSwizzleInput64.value);
	vector32	=	_mm512_load_ps(gSwizzleInput32.value);
	_mm512_store_pd(gSwizzleOutput64[0].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_CDAB));
	_mm512_store_ps(gSwizzleOutput32[0].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_CDAB));
	_mm512_store_pd(gSwizzleOutput64[1].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_BADC));
	_mm512_store_ps(gSwizzleOutput32[1].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_BADC));
	_mm512_store_pd(gSwizzleOutput64[2].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_AAAA));
	_mm512_store_ps(gSwizzleOutput32[2].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_AAAA));
	_mm512_store_pd(gSwizzleOutput64[3].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_BBBB));
	_mm512_store_ps(gSwizzleOutput32[3].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_BBBB));
	_mm512_store_pd(gSwizzleOutput64[4].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_CCCC));
	_mm512_store_ps(gSwizzleOutput32[4].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_CCCC));
	_mm512_store_pd(gSwizzleOutput64[5].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_DDDD));
	_mm512_store_ps(gSwizzleOutput32[5].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_DDDD));
	_mm512_store_pd(gSwizzleOutput64[6].value, _mm512_swizzle_pd(vector64, _MM_SWIZ_REG_DACB));
	_mm512_store_ps(gSwizzleOutput32[6].value, _mm512_swizzle_ps(vector32, _MM_SWIZ_REG_DACB));
}

//*****************************************************************************
int main(void)
{
int index;
int failures;
int control;
int sourceLane;
double expected;

	failures	=	0;
	for (index=0; index<16; index++)
	{
		gSwizzleInput32.bits[index]	=	(index == 0) ? 0x80000000U : 0x7fc00000U + index;
		if (index < 8)
		{
			gSwizzleInput64.bits[index]	=	(index == 0) ? 0x8000000000000000ULL : 0x7ff8000000000000ULL + index;
		}
	}
	KNC_AllSwizzles();
	for (control=0; control<7; control++)
	{
		for (index=0; index<16; index++)
		{
			sourceLane	=	(index & ~3) + gSwizzleLane[control][index & 3];
			if (gSwizzleOutput32[control].bits[index] != gSwizzleInput32.bits[sourceLane])
			{
				printf("FP32 swizzle %d lane %d failed\n", control, index);
				failures++;
			}
			if ((index < 8) && (gSwizzleOutput64[control].bits[index] != gSwizzleInput64.bits[sourceLane]))
			{
				printf("FP64 swizzle %d lane %d failed\n", control, index);
				failures++;
			}
		}
	}
	KNC_Lanes64(gDoubleOutput, gDoubleInput, gDoubleSigns);
	KNC_Lanes32(gFloatOutput, gFloatInput, gFloatSigns);
	for (index=0; index<16; index++)
	{
		if (index < 8)
		{
			expected	=	(index & 1) ? gDoubleInput[index] : -gDoubleInput[index];
			if ((gDoubleOutput[0][index] != gDoubleInput[index ^ 1]) ||
				(gDoubleOutput[1][index] != expected) ||
				(gDoubleOutput[2][index] != gDoubleInput[index ^ 1]) ||
				(gDoubleOutput[3][index] != gDoubleInput[index ^ 2]))
			{
				printf("FP64 lane operation %d failed\n", index);
				failures++;
			}
		}
		expected	=	(index & 1) ? gFloatInput[index] : -gFloatInput[index];
		if ((gFloatOutput[0][index] != gFloatInput[index ^ 1]) ||
			(gFloatOutput[1][index] != expected) ||
			(gFloatOutput[2][index] != gFloatInput[index ^ 1]))
		{
			printf("FP32 lane operation %d failed\n", index);
			failures++;
		}
	}
	if (failures == 0)
	{
		printf("KNC FP64 and FP32 lane regression passed\n");
	}
	return(failures != 0);
}
