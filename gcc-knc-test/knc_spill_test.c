//*****************************************************************************
//* Name:        knc_spill_test.c
//* Description: Test KNC FP64 and FP32 spills, reloads, moves and alignment.
//* Limitations: Input and output pointers must be aligned to 64 bytes.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added KNC vector register-pressure regression
//*	Dec 19,	2026	<GPT> Added FP32 vector spills and reloads
//*****************************************************************************

#include <stdint.h>
#include <stdio.h>

typedef double KNCVectorDouble __attribute__((vector_size(64)));
typedef float KNCVectorFloat __attribute__((vector_size(64)));

static double gInputA[8] __attribute__((aligned(64))) =
	{1.0, 2.0, 3.0, 4.0, -1.0, -2.0, 0.5, 8.0};
static double gInputB[8] __attribute__((aligned(64))) =
	{2.0, 4.0, 1.0, 3.0, 2.0, -1.0, 1.5, 2.0};
static double gInputC[8] __attribute__((aligned(64))) =
	{1.0, 2.0, 3.0, 4.0, 1.0, 2.0, 1.0, 4.0};
static double gOutput[8] __attribute__((aligned(64)));
static double gMoveOutput[8] __attribute__((aligned(64)));
static const double gExpected[8] =
	{4.0, 16.0, 1.0, 9.0, 0.0, 5.0, 1.5, 12.0};
static float gFloatInputA[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, -1, -2, 0.5, 8, 1, 2, 3, 4, -1, -2, 0.5, 8};
static float gFloatInputB[16] __attribute__((aligned(64))) =
	{2, 4, 1, 3, 2, -1, 1.5, 2, 2, 4, 1, 3, 2, -1, 1.5, 2};
static float gFloatInputC[16] __attribute__((aligned(64))) =
	{1, 2, 3, 4, 1, 2, 1, 4, 1, 2, 3, 4, 1, 2, 1, 4};
static float gFloatOutput[16] __attribute__((aligned(64)));

void KNC_PressureChain(double *output, const double *inputA,
					   const double *inputB, const double *inputC);
void KNC_RegisterMove(double *output, const double *input);
void KNC_PressureFP32(float *output, const float *inputA,
					  const float *inputB, const float *inputC);
int KNC_StackAlignment(void);

//*****************************************************************************
void KNC_PressureChain(double *output, const double *inputA,
					   const double *inputB, const double *inputC)
{
KNCVectorDouble vectorA;
KNCVectorDouble vectorB;
KNCVectorDouble vectorC;
KNCVectorDouble vectorResult;

	output	=	(double *)__builtin_assume_aligned(output, 64);
	inputA	=	(const double *)__builtin_assume_aligned(inputA, 64);
	inputB	=	(const double *)__builtin_assume_aligned(inputB, 64);
	inputC	=	(const double *)__builtin_assume_aligned(inputC, 64);
	vectorA	=	*(const KNCVectorDouble *)inputA;
	vectorB	=	*(const KNCVectorDouble *)inputB;
	vectorC	=	*(const KNCVectorDouble *)inputC;
	__asm__ __volatile__("" : "+v" (vectorA), "+v" (vectorB), "+v" (vectorC) : : "memory");
	// Force all three live vectors out of the register bank across this point.
	__asm__ __volatile__("" : : : "memory",
		"xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7",
		"xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15",
		"xmm16", "xmm17", "xmm18", "xmm19", "xmm20", "xmm21", "xmm22", "xmm23",
		"xmm24", "xmm25", "xmm26", "xmm27", "xmm28", "xmm29", "xmm30", "xmm31");
	vectorResult	=	(vectorA + vectorB - vectorC) * vectorB;
	*(KNCVectorDouble *)output = vectorResult;
}

//*****************************************************************************
void KNC_PressureFP32(float *output, const float *inputA,
					  const float *inputB, const float *inputC)
{
KNCVectorFloat vectorA;
KNCVectorFloat vectorB;
KNCVectorFloat vectorC;
KNCVectorFloat vectorResult;

	output	=	(float *)__builtin_assume_aligned(output, 64);
	inputA	=	(const float *)__builtin_assume_aligned(inputA, 64);
	inputB	=	(const float *)__builtin_assume_aligned(inputB, 64);
	inputC	=	(const float *)__builtin_assume_aligned(inputC, 64);
	vectorA	=	*(const KNCVectorFloat *)inputA;
	vectorB	=	*(const KNCVectorFloat *)inputB;
	vectorC	=	*(const KNCVectorFloat *)inputC;
	__asm__ __volatile__("" : "+v" (vectorA), "+v" (vectorB), "+v" (vectorC) : : "memory");
	// Force all three live vectors out of the register bank across this point.
	__asm__ __volatile__("" : : : "memory",
		"xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7",
		"xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15",
		"xmm16", "xmm17", "xmm18", "xmm19", "xmm20", "xmm21", "xmm22", "xmm23",
		"xmm24", "xmm25", "xmm26", "xmm27", "xmm28", "xmm29", "xmm30", "xmm31");
	vectorResult	=	(vectorA + vectorB - vectorC) * vectorB;
	*(KNCVectorFloat *)output = vectorResult;
}

//*****************************************************************************
void KNC_RegisterMove(double *output, const double *input)
{
register KNCVectorDouble first __asm__("xmm0");
register KNCVectorDouble second __asm__("xmm1");

	output	=	(double *)__builtin_assume_aligned(output, 64);
	input	=	(const double *)__builtin_assume_aligned(input, 64);
	first	=	*(const KNCVectorDouble *)input;
	__asm__ __volatile__("" : "+v" (first));
	second	=	first;
	__asm__ __volatile__("" : "+v" (second));
	*(KNCVectorDouble *)output = second;
}

//*****************************************************************************
int KNC_StackAlignment(void)
{
double stackVector[8] __attribute__((aligned(64)));
volatile uintptr_t address;

	__asm__ __volatile__("" : "=m" (stackVector));
	address	=	(uintptr_t)stackVector;
	return((address & 63u) == 0);
}

//*****************************************************************************
int main(void)
{
int index;
int failures;

	failures	=	0;
	KNC_PressureChain(gOutput, gInputA, gInputB, gInputC);
	KNC_PressureFP32(gFloatOutput, gFloatInputA, gFloatInputB, gFloatInputC);
	KNC_RegisterMove(gMoveOutput, gInputA);
	for (index=0; index<8; index++)
	{
		if (gOutput[index] != gExpected[index])
		{
			printf("pressure lane %d: got %.17g, expected %.17g\n",
					index, gOutput[index], gExpected[index]);
			failures++;
		}
		if (gMoveOutput[index] != gInputA[index])
		{
			printf("register move lane %d failed\n", index);
			failures++;
		}
	}
	for (index=0; index<16; index++)
	{
		if (gFloatOutput[index] != gExpected[index % 8])
		{
			printf("FP32 pressure lane %d: got %.9g, expected %.9g\n",
					index, gFloatOutput[index], gExpected[index % 8]);
			failures++;
		}
	}
	if (!KNC_StackAlignment())
	{
		printf("64-byte stack alignment failed\n");
		failures++;
	}
	if (failures == 0)
	{
		printf("KNC FP64 and FP32 spill, move and alignment regression passed\n");
	}
	return(failures != 0);
}
