//*****************************************************************************
//* Name:        knc_unaligned_test.c
//* Description: Numerical checks for element-aligned KNC vector accesses.
//* Limitations: Covers element-aligned FP64 and FP32 addresses.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added FP64 and FP32 unaligned-access regression
//*	Dec 19,	2026	<GPT> Reused the test data for the native unpack probe
//*	Dec 19,	2026	<GPT> Added protected-page load and store checks
//*****************************************************************************

#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

typedef double KNCUnalignedDouble __attribute__((vector_size(64), aligned(8), may_alias));
typedef float KNCUnalignedFloat __attribute__((vector_size(64), aligned(4), may_alias));

static double gDoubleInputA[24] __attribute__((aligned(64)));
static double gDoubleInputB[24] __attribute__((aligned(64)));
static double gDoubleOutput[24] __attribute__((aligned(64)));
static float gFloatInputA[48] __attribute__((aligned(64)));
static float gFloatInputB[48] __attribute__((aligned(64)));
static float gFloatOutput[48] __attribute__((aligned(64)));

void KNC_UnalignedFP64(double *output, const double *inputA, const double *inputB);
void KNC_UnalignedFP32(float *output, const float *inputA, const float *inputB);
static int KNC_PageBoundary(void);

#ifndef _KNC_NATIVE_TEST_
//*****************************************************************************
void KNC_UnalignedFP64(double *output, const double *inputA, const double *inputB)
{
KNCUnalignedDouble vectorA;
KNCUnalignedDouble vectorB;

	vectorA	=	*(const KNCUnalignedDouble *)inputA;
	vectorB	=	*(const KNCUnalignedDouble *)inputB;
	*(KNCUnalignedDouble *)output = vectorA + vectorB;
}

//*****************************************************************************
void KNC_UnalignedFP32(float *output, const float *inputA, const float *inputB)
{
KNCUnalignedFloat vectorA;
KNCUnalignedFloat vectorB;

	vectorA	=	*(const KNCUnalignedFloat *)inputA;
	vectorB	=	*(const KNCUnalignedFloat *)inputB;
	*(KNCUnalignedFloat *)output = vectorA + vectorB;
}
#endif

//*****************************************************************************
static int KNC_PageBoundary(void)
{
long pageSize;
unsigned char *mapping;
unsigned char *page;
double *doubleBoundary;
float *floatBoundary;
int failures;
int offset;
int index;

	failures	=	0;
	pageSize	=	sysconf(_SC_PAGESIZE);
	if (pageSize < 128)
	{
		printf("Cannot determine a usable page size\n");
		failures++;
	}
	else
	{
		mapping	=	(unsigned char *)mmap(NULL, (size_t)(3 * pageSize),
				PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (mapping == MAP_FAILED)
		{
			printf("Cannot allocate protected-page test memory\n");
			failures++;
		}
		else
		{
			page	=	mapping + pageSize;
			if ((mprotect(mapping, (size_t)pageSize, PROT_NONE) != 0) ||
				(mprotect(page + pageSize, (size_t)pageSize, PROT_NONE) != 0))
			{
				printf("Cannot protect the neighboring pages\n");
				failures++;
			}
			else
			{
				for (offset=0; offset<3; offset++)
				{
					doubleBoundary	=	(double *)page;
					floatBoundary	=	(float *)page;
					if (offset == 1)
					{
						doubleBoundary	=	(double *)(page + pageSize - 64);
						floatBoundary	=	(float *)(page + pageSize - 64);
					}
					else if (offset == 2)
					{
						doubleBoundary	=	(double *)(page + pageSize - 72);
						floatBoundary	=	(float *)(page + pageSize - 68);
					}
					for (index=0; index<8; index++)
					{
						doubleBoundary[index]	=	(double)index;
					}
					KNC_UnalignedFP64(gDoubleOutput + 1, doubleBoundary, gDoubleInputB);
					KNC_UnalignedFP64(doubleBoundary, doubleBoundary, gDoubleInputB);
					for (index=0; index<8; index++)
					{
						if ((gDoubleOutput[index + 1] != (double)(3 * index + 1)) ||
							(doubleBoundary[index] != (double)(3 * index + 1)))
						{
							printf("FP64 page boundary %d lane %d failed\n", offset, index);
							failures++;
						}
					}
					for (index=0; index<16; index++)
					{
						floatBoundary[index]	=	(float)index;
					}
					KNC_UnalignedFP32(gFloatOutput + 1, floatBoundary, gFloatInputB);
					KNC_UnalignedFP32(floatBoundary, floatBoundary, gFloatInputB);
					for (index=0; index<16; index++)
					{
						if ((gFloatOutput[index + 1] != (float)(3 * index + 1)) ||
							(floatBoundary[index] != (float)(3 * index + 1)))
						{
							printf("FP32 page boundary %d lane %d failed\n", offset, index);
							failures++;
						}
					}
				}
			}
			munmap(mapping, (size_t)(3 * pageSize));
		}
	}
	return(failures);
}

//*****************************************************************************
int main(void)
{
int index;
int offset;
int failures;

	failures	=	0;
	for (index=0; index<24; index++)
	{
		gDoubleInputA[index]	=	(double)index;
		gDoubleInputB[index]	=	(double)(2 * index + 1);
	}
	for (index=0; index<48; index++)
	{
		gFloatInputA[index]	=	(float)index;
		gFloatInputB[index]	=	(float)(2 * index + 1);
	}
	for (offset=0; offset<8; offset++)
	{
		for (index=0; index<24; index++)
		{
			gDoubleOutput[index]	=	-1.0;
		}
		KNC_UnalignedFP64(&gDoubleOutput[offset], &gDoubleInputA[offset], &gDoubleInputB[offset]);
		for (index=0; index<24; index++)
		{
			if ((index >= offset) && (index < (offset + 8)))
			{
				if (gDoubleOutput[index] != (gDoubleInputA[index] + gDoubleInputB[index]))
				{
					printf("FP64 offset %d lane %d failed\n", offset, index - offset);
					failures++;
				}
			}
			else if (gDoubleOutput[index] != -1.0)
			{
				printf("FP64 offset %d changed guard %d\n", offset, index);
				failures++;
			}
		}
	}
	for (offset=0; offset<16; offset++)
	{
		for (index=0; index<48; index++)
		{
			gFloatOutput[index]	=	-1.0f;
		}
		KNC_UnalignedFP32(&gFloatOutput[offset], &gFloatInputA[offset], &gFloatInputB[offset]);
		for (index=0; index<48; index++)
		{
			if ((index >= offset) && (index < (offset + 16)))
			{
				if (gFloatOutput[index] != (gFloatInputA[index] + gFloatInputB[index]))
				{
					printf("FP32 offset %d lane %d failed\n", offset, index - offset);
					failures++;
				}
			}
			else if (gFloatOutput[index] != -1.0f)
			{
				printf("FP32 offset %d changed guard %d\n", offset, index);
				failures++;
			}
		}
	}
	failures	+=	KNC_PageBoundary();
	if (failures == 0)
	{
		printf("KNC unaligned vector regression passed\n");
	}
	return(failures != 0);
}
