//*****************************************************************************
//* Name:        knc_fftw_bench.c
//* Description: Check and time batched double-precision FFTW transforms.
//* Limitations: Reports wall time for one thread and FFTW_ESTIMATE plans.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added common FFTW correctness and timing program
//*****************************************************************************

#include <math.h>
#include <stdio.h>
#include <sys/time.h>
#include <fftw3.h>

static const int gSizes[] = {64, 256, 512};

//*****************************************************************************
int main(void)
{
const int batchCount = 4;
const int repetitions = 2000;
const double twoPi = 6.283185307179586476925286766559;
fftw_complex *input;
fftw_complex *output;
fftw_plan plan;
struct timeval startTime;
struct timeval endTime;
char *planText;
int sizeIndex;
int transformSize;
int index;
int batch;
int frequency;
int sample;
int iteration;
int failures;
double angle;
double expectedReal;
double expectedImaginary;
double elapsed;

	failures	=	0;
	for (sizeIndex=0; sizeIndex<(int)(sizeof(gSizes) / sizeof(gSizes[0])); sizeIndex++)
	{
		transformSize	=	gSizes[sizeIndex];
		input	=	(fftw_complex *)fftw_malloc(sizeof(fftw_complex) * batchCount * transformSize);
		output	=	(fftw_complex *)fftw_malloc(sizeof(fftw_complex) * batchCount * transformSize);
		if ((input == NULL) || (output == NULL))
		{
			printf("FFTW benchmark allocation failed for size %d\n", transformSize);
			failures++;
		}
		else
		{
			for (index=0; index<batchCount * transformSize; index++)
			{
				input[index][0]	=	(double)((index % 11) - 5);
				input[index][1]	=	(double)((index % 7) - 3);
			}
			plan	=	fftw_plan_many_dft(1, &transformSize, batchCount,
									input, NULL, 1, transformSize, output, NULL, 1, transformSize,
									FFTW_FORWARD, FFTW_ESTIMATE);
			if (plan == NULL)
			{
				printf("FFTW benchmark plan failed for size %d\n", transformSize);
				failures++;
			}
			else
			{
				planText	=	fftw_sprint_plan(plan);
				if (planText != NULL)
				{
					printf("Size %d plan: %s\n", transformSize, planText);
					fftw_free(planText);
				}
				fftw_execute(plan);
				for (batch=0; batch<batchCount; batch++)
				{
					for (frequency=0; frequency<transformSize; frequency++)
					{
						expectedReal	=	0.0;
						expectedImaginary	=	0.0;
						for (sample=0; sample<transformSize; sample++)
						{
							index	=	batch * transformSize + sample;
							angle	=	-twoPi * frequency * sample / transformSize;
							expectedReal	+=	input[index][0] * cos(angle) - input[index][1] * sin(angle);
							expectedImaginary	+=	input[index][0] * sin(angle) + input[index][1] * cos(angle);
						}
						index	=	batch * transformSize + frequency;
						if (!(fabs(output[index][0] - expectedReal) <= 1.0e-9 * (1 + transformSize)) ||
							!(fabs(output[index][1] - expectedImaginary) <= 1.0e-9 * (1 + transformSize)))
						{
							printf("FFTW benchmark size %d batch %d frequency %d failed\n",
									transformSize, batch, frequency);
							failures++;
						}
					}
				}
				gettimeofday(&startTime, NULL);
				for (iteration=0; iteration<repetitions; iteration++)
				{
					fftw_execute(plan);
				}
				gettimeofday(&endTime, NULL);
				elapsed	=	(endTime.tv_sec - startTime.tv_sec) +
							(endTime.tv_usec - startTime.tv_usec) * 1.0e-6;
				printf("Size %d: %d batches of %d transforms in %.6f seconds\n",
						transformSize, repetitions, batchCount, elapsed);
				fftw_destroy_plan(plan);
			}
		}
		fftw_free(input);
		fftw_free(output);
	}
	if (failures == 0)
	{
		printf("FFTW benchmark numerical checks passed\n");
	}
	return(failures != 0);
}
