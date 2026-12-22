//*****************************************************************************
//* Name:        knc_fftw_fp32_bench.c
//* Description: Check and time batched single-precision FFTW transforms.
//* Limitations: Reports wall time for one thread and FFTW_ESTIMATE plans.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added common FFTW correctness and timing program
//*	Dec 19,	2026	<GPT> Adapted FFTW timing program for single precision
//*****************************************************************************

#include <math.h>
#include <stdio.h>
#include <sys/time.h>
#include <fftw3.h>

static const int gSizes[] = {64, 256, 512};

//*****************************************************************************
int main(void)
{
const int batchCount = 8;
const int repetitions = 2000;
const double twoPi = 6.283185307179586476925286766559;
fftwf_complex *input;
fftwf_complex *output;
fftwf_plan plan;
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
		input	=	(fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * batchCount * transformSize);
		output	=	(fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * batchCount * transformSize);
		if ((input == NULL) || (output == NULL))
		{
			printf("FFTW FP32 benchmark allocation failed for size %d\n", transformSize);
			failures++;
		}
		else
		{
			for (index=0; index<batchCount * transformSize; index++)
			{
				input[index][0]	=	(double)((index % 11) - 5);
				input[index][1]	=	(double)((index % 7) - 3);
			}
			plan	=	fftwf_plan_many_dft(1, &transformSize, batchCount,
									input, NULL, 1, transformSize, output, NULL, 1, transformSize,
									FFTW_FORWARD, FFTW_ESTIMATE);
			if (plan == NULL)
			{
				printf("FFTW FP32 benchmark plan failed for size %d\n", transformSize);
				failures++;
			}
			else
			{
				planText	=	fftwf_sprint_plan(plan);
				if (planText != NULL)
				{
					printf("Size %d plan: %s\n", transformSize, planText);
					fftwf_free(planText);
				}
				fftwf_execute(plan);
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
						if (!(fabs(output[index][0] - expectedReal) <= 2.0e-5 * (1 + transformSize)) ||
							!(fabs(output[index][1] - expectedImaginary) <= 2.0e-5 * (1 + transformSize)))
						{
							printf("FFTW FP32 benchmark size %d batch %d frequency %d failed\n",
									transformSize, batch, frequency);
							failures++;
						}
					}
				}
				gettimeofday(&startTime, NULL);
				for (iteration=0; iteration<repetitions; iteration++)
				{
					fftwf_execute(plan);
				}
				gettimeofday(&endTime, NULL);
				elapsed	=	(endTime.tv_sec - startTime.tv_sec) +
							(endTime.tv_usec - startTime.tv_usec) * 1.0e-6;
				printf("Size %d: %d batches of %d transforms in %.6f seconds\n",
						transformSize, repetitions, batchCount, elapsed);
				fftwf_destroy_plan(plan);
			}
		}
		fftwf_free(input);
		fftwf_free(output);
	}
	if (failures == 0)
	{
		printf("FFTW FP32 benchmark numerical checks passed\n");
	}
	return(failures != 0);
}
