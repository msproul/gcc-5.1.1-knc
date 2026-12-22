//*****************************************************************************
//* Name:        knc_fftw_test.c
//* Description: Compare batched FFTW transforms with a direct scalar DFT.
//* Limitations: Tests double-precision batched complex transforms.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 19,	2026	<GPT> Added out-of-tree FFTW numerical regression
//*	Dec 19,	2026	<GPT> Added inverse, in-place and non-power-of-two transforms
//*	Dec 19,	2026	<GPT> Added larger composite transforms and KCVI plan check
//*****************************************************************************

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <fftw3.h>

static const int gTransformSizes[] = {2, 3, 4, 5, 8, 12, 16, 32, 64, 128, 192, 256, 384, 512};

//*****************************************************************************
int main(void)
{
const double twoPi = 6.283185307179586476925286766559;
const int batchCount = 4;
fftw_complex *input;
fftw_complex *output;
fftw_complex *original;
fftw_plan plan;
char *planText;
int sizeIndex;
int directionIndex;
int inPlace;
int direction;
int sizeCount;
int transformSize;
int batch;
int frequency;
int sample;
int index;
int failures;
int kcviPlans;
int largeKcviPlans;
double angle;
double expectedReal;
double expectedImaginary;
double tolerance;

	failures	=	0;
	kcviPlans	=	0;
	largeKcviPlans	=	0;
	sizeCount	=	sizeof(gTransformSizes) / sizeof(gTransformSizes[0]);
	for (sizeIndex=0; sizeIndex<sizeCount; sizeIndex++)
	{
		transformSize	=	gTransformSizes[sizeIndex];
		for (directionIndex=0; directionIndex<2; directionIndex++)
		{
			direction	=	(directionIndex == 0) ? FFTW_FORWARD : FFTW_BACKWARD;
			for (inPlace=0; inPlace<2; inPlace++)
			{
				input	=	(fftw_complex *)fftw_malloc(sizeof(fftw_complex) * batchCount * transformSize);
				original	=	(fftw_complex *)fftw_malloc(sizeof(fftw_complex) * batchCount * transformSize);
				output	=	inPlace ? input : (fftw_complex *)fftw_malloc(sizeof(fftw_complex) * batchCount * transformSize);
				if ((input == NULL) || (output == NULL) || (original == NULL))
				{
					printf("FFTW allocation failed for size %d\n", transformSize);
					failures++;
				}
				else
				{
					for (index=0; index<batchCount * transformSize; index++)
					{
						input[index][0]	=	(double)((index % 11) - 5);
						input[index][1]	=	(double)((index % 7) - 3);
						original[index][0]	=	input[index][0];
						original[index][1]	=	input[index][1];
					}
					plan	=	fftw_plan_many_dft(1, &transformSize, batchCount,
											input, NULL, 1, transformSize, output, NULL, 1, transformSize,
											direction, FFTW_ESTIMATE);
					if (plan == NULL)
					{
						printf("FFTW plan failed for size %d\n", transformSize);
						failures++;
					}
					else
					{
						planText	=	fftw_sprint_plan(plan);
						if (planText != NULL)
						{
							printf("FFTW size %d %s %s plan: %s\n", transformSize,
									direction == FFTW_FORWARD ? "forward" : "backward",
									inPlace ? "in-place" : "out-of-place", planText);
							if (strstr(planText, "kcvi") != NULL)
							{
								kcviPlans++;
						if (transformSize > 128)
						{
							largeKcviPlans++;
						}
							}
							fftw_free(planText);
						}
						fftw_execute(plan);
						tolerance	=	1.0e-9 * (1 + transformSize);
						for (batch=0; batch<batchCount; batch++)
						{
							for (frequency=0; frequency<transformSize; frequency++)
							{
								expectedReal		=	0.0;
								expectedImaginary	=	0.0;
								for (sample=0; sample<transformSize; sample++)
								{
									index	=	batch * transformSize + sample;
									angle	=	direction * twoPi * frequency * sample / transformSize;
									expectedReal	+=	original[index][0] * cos(angle) - original[index][1] * sin(angle);
									expectedImaginary	+=	original[index][0] * sin(angle) + original[index][1] * cos(angle);
								}
								index	=	batch * transformSize + frequency;
								if (!(fabs(output[index][0] - expectedReal) <= tolerance) ||
									!(fabs(output[index][1] - expectedImaginary) <= tolerance))
								{
									printf("FFTW size %d direction %d in-place %d batch %d frequency %d failed\n",
											transformSize, direction, inPlace, batch, frequency);
									failures++;
								}
							}
						}
						fftw_destroy_plan(plan);
					}
				}
				if (!inPlace)
				{
					fftw_free(output);
				}
				fftw_free(original);
				fftw_free(input);
			}
		}
	}
	if (kcviPlans == 0)
	{
		printf("FFTW did not select a KCVI plan; KNC codelets were not verified\n");
		failures++;
	}
	if (largeKcviPlans == 0)
	{
		printf("FFTW did not select a KCVI plan for a larger transform\n");
		failures++;
	}
	if (failures == 0)
	{
		printf("FFTW numerical regression passed with %d KCVI plans (%d larger transforms)\n",
				kcviPlans, largeKcviPlans);
	}
	return(failures != 0);
}
