//*****************************************************************************
//* Name:        knc_intrinsic_unaligned.c
//* Description: Test byte-misaligned vectors and protected-page boundaries.
//* Limitations: Requires mmap, mprotect, and anonymous memory on the Phi.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added KNC unaligned byte and page-boundary regression
//*	Dec 19,	2026	<GPT> Test byte-unaligned Intel-style intrinsics
//*****************************************************************************

#include <stdio.h>
#include <immintrin.h>

#if !defined(__KNC__) || defined(__AVX512F__) || defined(__AVX2__)
#error "This regression requires KNC without AVX512F or AVX2"
#endif
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>


static unsigned char gInputBytes[128] __attribute__((aligned(64)));
static unsigned char gOutputBytes[128] __attribute__((aligned(64)));

void KNC_ByteFP64(unsigned char *output, const unsigned char *input);
void KNC_ByteFP32(unsigned char *output, const unsigned char *input);
static int CheckDouble(const unsigned char *data);
static int CheckFloat(const unsigned char *data);
static int CheckGuard(const unsigned char *data, int offset);

//*****************************************************************************
void KNC_ByteFP64(unsigned char *output, const unsigned char *input)
{
__m512d vectorA;

	vectorA	=	_mm512_loadu_pd(input);
	_mm512_storeu_pd(output, _mm512_add_pd(vectorA, vectorA));
}

//*****************************************************************************
void KNC_ByteFP32(unsigned char *output, const unsigned char *input)
{
__m512 vectorA;

	vectorA	=	_mm512_loadu_ps(input);
	_mm512_storeu_ps(output, _mm512_add_ps(vectorA, vectorA));
}

//*****************************************************************************
static int CheckDouble(const unsigned char *data)
{
int index;
int failures;
double value;

	failures	=	0;
	for (index=0; index<8; index++)
	{
		memcpy(&value, data + (index * 8), sizeof(value));
		if (value != (double)(2 * (index + 1)))
		{
			failures++;
		}
	}
	return(failures);
}

//*****************************************************************************
static int CheckFloat(const unsigned char *data)
{
int index;
int failures;
float value;

	failures	=	0;
	for (index=0; index<16; index++)
	{
		memcpy(&value, data + (index * 4), sizeof(value));
		if (value != (float)(2 * (index + 1)))
		{
			failures++;
		}
	}
	return(failures);
}

//*****************************************************************************
static int CheckGuard(const unsigned char *data, int offset)
{
int index;
int failures;

	failures	=	0;
	for (index=0; index<128; index++)
	{
		if (((index < offset) || (index >= (offset + 64))) && (data[index] != 0x5a))
		{
			failures++;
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
long pageSize;
unsigned char *mapping;
unsigned char *page;
unsigned char *boundary;
double doubleValue;
float floatValue;

	failures	=	0;
	for (offset=1; offset<8; offset++)
	{
		for (index=0; index<8; index++)
		{
			doubleValue	=	(double)(index + 1);
			memcpy(gInputBytes + offset + (index * 8), &doubleValue, sizeof(doubleValue));
		}
		memset(gOutputBytes, 0x5a, sizeof(gOutputBytes));
		KNC_ByteFP64(gOutputBytes + offset, gInputBytes + offset);
		failures	+=	CheckDouble(gOutputBytes + offset);
		failures	+=	CheckGuard(gOutputBytes, offset);

		for (index=0; index<16; index++)
		{
			floatValue	=	(float)(index + 1);
			memcpy(gInputBytes + offset + (index * 4), &floatValue, sizeof(floatValue));
		}
		memset(gOutputBytes, 0x5a, sizeof(gOutputBytes));
		KNC_ByteFP32(gOutputBytes + offset, gInputBytes + offset);
		failures	+=	CheckFloat(gOutputBytes + offset);
		failures	+=	CheckGuard(gOutputBytes, offset);
	}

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
					boundary	=	page;
					if (offset == 1)
					{
						boundary	=	page + pageSize - 64;
					}
					else if (offset == 2)
					{
						boundary	=	page + pageSize - 65;
					}
					for (index=0; index<8; index++)
					{
						doubleValue	=	(double)(index + 1);
						memcpy(boundary + (index * 8), &doubleValue, sizeof(doubleValue));
					}
					KNC_ByteFP64(gOutputBytes + 1, boundary);
					failures	+=	CheckDouble(gOutputBytes + 1);
					KNC_ByteFP64(boundary, boundary);
					failures	+=	CheckDouble(boundary);
					for (index=0; index<16; index++)
					{
						floatValue	=	(float)(index + 1);
						memcpy(boundary + (index * 4), &floatValue, sizeof(floatValue));
					}
					KNC_ByteFP32(gOutputBytes + 1, boundary);
					failures	+=	CheckFloat(gOutputBytes + 1);
					KNC_ByteFP32(boundary, boundary);
					failures	+=	CheckFloat(boundary);
				}
			}
			munmap(mapping, (size_t)(3 * pageSize));
		}
	}
	if (failures == 0)
	{
		printf("KNC unaligned intrinsic and page-boundary regression passed\n");
	}
	else
	{
		printf("KNC byte/page regression failures: %d\n", failures);
	}
	return(failures != 0);
}
