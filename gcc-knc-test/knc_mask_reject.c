//*****************************************************************************
//* Name:        knc_mask_reject.c
//* Description: Verify that unimplemented AVX-512 masked intrinsics are rejected.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added negative test for unsupported masked intrinsic
//*	Dec 19,	2026	<GPT> Check masked multiply after enabling masked addition
//*****************************************************************************

#include <immintrin.h>

void KNC_RejectMaskedMultiply(double *output, const double *inputA,
						 const double *inputB);

//*****************************************************************************
void KNC_RejectMaskedMultiply(double *output, const double *inputA,
						 const double *inputB)
{
__m512d vectorA;
__m512d vectorB;

	vectorA	=	_mm512_load_pd(inputA);
	vectorB	=	_mm512_load_pd(inputB);
	vectorA	=	_mm512_mask_mul_pd(vectorA, 1, vectorA, vectorB);
	_mm512_store_pd(output, vectorA);
}
