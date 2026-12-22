//*****************************************************************************
//* Name:        knc_abi_callee.c
//* Description: Separately compiled FP64 and FP32 vector argument callees.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added vector argument and return callees
//*	Dec 19,	2026	<GPT> Added nine-argument vector callees
//*	Dec 19,	2026	<GPT> Added scalar stack argument callee
//*****************************************************************************

#include "knc_vector_abi.h"

//*****************************************************************************
__m512d KNC_ABIAdd64(__m512d vectorA, __m512d vectorB)
{
__m512d result;

	result	=	_mm512_add_pd(vectorA, vectorB);
	return(result);
}

//*****************************************************************************
__m512 KNC_ABIAdd32(__m512 vectorA, __m512 vectorB)
{
__m512 result;

	result	=	_mm512_add_ps(vectorA, vectorB);
	return(result);
}

//*****************************************************************************
__m512d KNC_ABIMany64(__m512d vectorA, __m512d vectorB, __m512d vectorC,
					  __m512d vectorD, __m512d vectorE, __m512d vectorF,
					  __m512d vectorG, __m512d vectorH, __m512d vectorI)
{
__m512d result;

	result	=	vectorA - vectorB + vectorC - vectorD + vectorE - vectorF
				+ vectorG - vectorH + vectorI;
	return(result);
}

//*****************************************************************************
__m512 KNC_ABIMany32(__m512 vectorA, __m512 vectorB, __m512 vectorC,
					 __m512 vectorD, __m512 vectorE, __m512 vectorF,
					 __m512 vectorG, __m512 vectorH, __m512 vectorI)
{
__m512 result;

	result	=	vectorA - vectorB + vectorC - vectorD + vectorE - vectorF
				+ vectorG - vectorH + vectorI;
	return(result);
}

//*****************************************************************************
long KNC_ABIScalarMany(long valueA, long valueB, long valueC, long valueD,
					   long valueE, long valueF, long valueG, long valueH, long valueI)
{
long result;

	result	=	valueA + 2 * valueB + 3 * valueC + 4 * valueD + 5 * valueE
				+ 6 * valueF + 7 * valueG + 8 * valueH + 9 * valueI;
	return(result);
}
