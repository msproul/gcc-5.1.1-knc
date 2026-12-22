//*****************************************************************************
//* Name:        knc_gather_probe.c
//* Description: Test native KNC FP32 gather completion and data bits.
//* Limitations: Requires mmap and mprotect; tests element-aligned addresses.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added signed, repeated and page-edge gather tests
//*	Dec 19,	2026	<GPT> Check compiler intrinsic at protected-page edges
//*	Dec 19,	2026	<GPT> Check native scatter completion and overlapping indices
//*****************************************************************************

#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <immintrin.h>

static int gIndices[16] __attribute__((aligned(64)));
static unsigned int gOutput[16] __attribute__((aligned(64)));
static unsigned int gInput[64] __attribute__((aligned(64)));
static unsigned int gScatterMemory[64] __attribute__((aligned(64)));
static union { float value[16]; unsigned int bits[16]; } gIntrinsicOutput __attribute__((aligned(64)));

int KNC_GatherProbe(void *output, const void *base, const int *indices);
int KNC_ScatterProbe(void *base, const int *indices, const void *values);
void KNC_GatherIntrinsic(const void *base, const int *indices);

//*****************************************************************************
void KNC_GatherIntrinsic(const void *base, const int *indices)
{
__m512i vectorIndices;
__m512 values;

	vectorIndices	=	_mm512_set_epi32(indices[15], indices[14], indices[13], indices[12],
										 indices[11], indices[10], indices[9], indices[8],
										 indices[7], indices[6], indices[5], indices[4],
										 indices[3], indices[2], indices[1], indices[0]);
	values	=	_mm512_i32gather_ps(vectorIndices, base, _MM_SCALE_4);
	_mm512_store_ps(gIntrinsicOutput.value, values);
}

//*****************************************************************************
static int CheckGather(const unsigned int *base)
{
int lane;
int iterations;
int failures;

	failures	=	0;
	iterations	=	KNC_GatherProbe(gOutput, base, gIndices);
	KNC_GatherIntrinsic(base, gIndices);
	if ((iterations < 1) || (iterations > 16))
	{
		printf("Gather completion count %d is invalid\n", iterations);
		failures++;
	}
	for (lane=0; lane<16; lane++)
	{
		if (gOutput[lane] != base[gIndices[lane]])
		{
			printf("Gather lane %d, index %d failed\n", lane, gIndices[lane]);
			failures++;
		}
		if (gIntrinsicOutput.bits[lane] != base[gIndices[lane]])
		{
			printf("Intrinsic gather lane %d, index %d failed\n", lane, gIndices[lane]);
			failures++;
		}
	}
	return(failures);
}

//*****************************************************************************
static int CheckScatter(unsigned int *base)
{
int lane;
int laterLane;
int lastLane;
int iterations;
int failures;

	failures	=	0;
	iterations	=	KNC_ScatterProbe(base, gIndices, gInput);
	if ((iterations < 1) || (iterations > 16))
	{
		printf("Scatter completion count %d is invalid\n", iterations);
		failures++;
	}
	for (lane=0; lane<16; lane++)
	{
		lastLane	=	lane;
		for (laterLane=lane+1; laterLane<16; laterLane++)
		{
			if (gIndices[laterLane] == gIndices[lane])
			{
				lastLane	=	laterLane;
			}
		}
		if (base[gIndices[lane]] != gInput[lastLane])
		{
			printf("Scatter lane %d, index %d failed\n", lane, gIndices[lane]);
			failures++;
		}
	}
	return(failures);
}

//*****************************************************************************
int main(void)
{
int lane;
int failures;
long pageSize;
unsigned char *mapping;
unsigned int *page;

	failures	=	0;
	for (lane=0; lane<64; lane++)
	{
		gInput[lane]	=	0x7fc00000U + lane;
		gScatterMemory[lane]	=	0xdeadbeefU;
	}
	gInput[24]	=	0x80000000U;
	gInput[25]	=	0x7f800001U;
	for (lane=0; lane<16; lane++)
	{
		gIndices[lane]	=	(lane % 5) - 8;
	}
	failures	+=	CheckGather(gInput + 32);
	failures	+=	CheckScatter(gScatterMemory + 32);
	for (lane=0; lane<64; lane++)
	{
		if (((lane < 24) || (lane > 28)) && (gScatterMemory[lane] != 0xdeadbeefU))
		{
			printf("Scatter wrote unexpected index %d\n", lane);
			failures++;
		}
	}

	pageSize	=	sysconf(_SC_PAGESIZE);
	if (pageSize < 128)
	{
		printf("Invalid page size for gather test\n");
		failures++;
	}
	else
	{
		mapping	=	(unsigned char *)mmap(NULL, pageSize * 3, PROT_NONE,
										MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (mapping == MAP_FAILED)
		{
			printf("Gather page mapping failed\n");
			failures++;
		}
		else
		{
			if (mprotect(mapping + pageSize, pageSize, PROT_READ | PROT_WRITE) != 0)
			{
				printf("Gather page protection failed\n");
				failures++;
			}
			else
			{
				page	=	(unsigned int *)(mapping + pageSize);
				for (lane=0; lane<16; lane++)
				{
					page[lane]	=	0x3f800000U + lane;
					page[(pageSize / 4) - 16 + lane]	=	0x40000000U + lane;
					gIndices[lane]	=	lane;
				}
				failures	+=	CheckGather(page);
				failures	+=	CheckGather(page + (pageSize / 4) - 16);
				failures	+=	CheckScatter(page);
				failures	+=	CheckScatter(page + (pageSize / 4) - 16);
			}
			munmap(mapping, pageSize * 3);
		}
	}
	if (failures == 0)
	{
		printf("KNC native FP32 gather and scatter probes passed\n");
	}
	return(failures != 0);
}
