//*****************************************************************************
//* Name:        knc_vector_abi.h
//* Description: Shared declarations for separately compiled vector ABI tests.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added FP64 and FP32 vector argument and return tests
//*	Dec 19,	2026	<GPT> Added nine-argument vector calling tests
//*	Dec 19,	2026	<GPT> Added scalar stack argument regression
//*****************************************************************************

#ifndef _KNC_VECTOR_ABI_H_
#define _KNC_VECTOR_ABI_H_

#include <immintrin.h>

__m512d KNC_ABIAdd64(__m512d vectorA, __m512d vectorB);
__m512 KNC_ABIAdd32(__m512 vectorA, __m512 vectorB);
__m512d KNC_ABIMany64(__m512d vectorA, __m512d vectorB, __m512d vectorC,
					  __m512d vectorD, __m512d vectorE, __m512d vectorF,
					  __m512d vectorG, __m512d vectorH, __m512d vectorI);
__m512 KNC_ABIMany32(__m512 vectorA, __m512 vectorB, __m512 vectorC,
					 __m512 vectorD, __m512 vectorE, __m512 vectorF,
					 __m512 vectorG, __m512 vectorH, __m512 vectorI);
long KNC_ABIScalarMany(long valueA, long valueB, long valueC, long valueD,
					   long valueE, long valueF, long valueG, long valueH, long valueI);
void KNC_ABICaller64(double *output, const double *inputA, const double *inputB);
void KNC_ABICaller32(float *output, const float *inputA, const float *inputB);
void KNC_ABIManyCaller64(double *output, const double *inputA, const double *inputB);
void KNC_ABIManyCaller32(float *output, const float *inputA, const float *inputB);

#endif
