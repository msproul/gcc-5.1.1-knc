//*****************************************************************************
//* Name:        knc_fftw_plancheck.c
//* Description: Verify and time the same measured single-thread FFTW plan.
//*****************************************************************************
//* Edit History
//*****************************************************************************
//*	Dec 20,	2026	<GPT> Check exact FFTW plans before timing them
//*	Dec 20,	2026	<GPT> Check both even and odd frequency bins
//*	Dec 20,	2026	<GPT> Check a deterministic complex round trip
//*	Dec 20,	2026	<GPT> Cover all four large 2D benchmark sizes
//*	Dec 20,	2026	<GPT> Add matching one-dimensional FFT benchmarks
//*	Dec 20,	2026	<GPT> Time repeated executions for stable small FFT results
//*****************************************************************************

#include <fftw3.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

static int CheckSize(int size, int dimensions)
{
fftw_complex *data;
fftw_plan plan;
fftw_plan inverse;
struct timespec start;
struct timespec finish;
double elapsed;
double total;
double worstError;
double error;
double expectedReal;
double expectedImag;
size_t count;
size_t index;
int iteration;
int executions;

	count = dimensions == 1 ? (size_t)size : (size_t)size * size;
	data = fftw_malloc(count * sizeof(*data));
	if (data == NULL)
	{
		printf("Allocation failed for size %d with %d dimensions\n", size, dimensions);
		return 1;
	}
	fftw_set_timelimit(30.0);
	if (dimensions == 1)
		plan = fftw_plan_dft_1d(size, data, data, FFTW_FORWARD, FFTW_MEASURE);
	else
		plan = fftw_plan_dft_2d(size, size, data, data, FFTW_FORWARD, FFTW_MEASURE);
	if (plan == NULL)
	{
		printf("Planning failed for size %d with %d dimensions\n", size, dimensions);
		fftw_free(data);
		return 1;
	}
	printf("Plan for size %d, dimensions %d:\n", size, dimensions);
	fftw_print_plan(plan);
	printf("\n");
	for (index=0; index<count; index++)
	{
		data[index][0] = 0;
		data[index][1] = 0;
	}
	data[0][0] = 1;
	data[size / 2][0] = 0.25;
	fftw_execute(plan);
	worstError = 0;
	for (index=0; index<count; index++)
	{
		error = fabs(data[index][0] - ((index & 1) ? 0.75 : 1.25))
			+ fabs(data[index][1]);
		if (!isfinite(error))
		{
			printf("Non-finite result at element %lu\n", (unsigned long)index);
			fftw_destroy_plan(plan);
			fftw_free(data);
			return 1;
		}
		if (error > worstError)
			worstError = error;
	}
	printf("Impulse maximum error: %.12g\n", worstError);
	if (worstError > 1e-9)
	{
		fftw_destroy_plan(plan);
		fftw_free(data);
		return 1;
	}
	if (dimensions == 1)
		inverse = fftw_plan_dft_1d(size, data, data, FFTW_BACKWARD, FFTW_ESTIMATE);
	else
		inverse = fftw_plan_dft_2d(size, size, data, data, FFTW_BACKWARD, FFTW_ESTIMATE);
	if (inverse == NULL)
	{
		printf("Inverse planning failed for size %d with %d dimensions\n", size, dimensions);
		fftw_destroy_plan(plan);
		fftw_free(data);
		return 1;
	}
	for (index=0; index<count; index++)
	{
		data[index][0] = ((int)((index * 17) % 101) - 50) / 50.0;
		data[index][1] = ((int)((index * 13) % 97) - 48) / 48.0;
	}
	fftw_execute(plan);
	fftw_execute(inverse);
	worstError = 0;
	for (index=0; index<count; index++)
	{
		expectedReal = ((int)((index * 17) % 101) - 50) / 50.0;
		expectedImag = ((int)((index * 13) % 97) - 48) / 48.0;
		error = fabs(data[index][0] / count - expectedReal)
			+ fabs(data[index][1] / count - expectedImag);
		if (!isfinite(error) || error > worstError)
			worstError = error;
	}
	fftw_destroy_plan(inverse);
	printf("Complex round-trip maximum error: %.12g\n", worstError);
	if (!isfinite(worstError) || worstError > 1e-9)
	{
		fftw_destroy_plan(plan);
		fftw_free(data);
		return 1;
	}
	for (iteration=0; iteration<3; iteration++)
	{
		total = 0;
		executions = 0;
		do
		{
			for (index=0; index<count; index++)
			{
				data[index][0] = 0;
				data[index][1] = 0;
			}
			data[0][0] = 1;
			data[size / 2][0] = 0.25;
			if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
			{
				perror("clock_gettime");
				fftw_destroy_plan(plan);
				fftw_free(data);
				return 1;
			}
			fftw_execute(plan);
			if (clock_gettime(CLOCK_MONOTONIC, &finish) != 0)
			{
				perror("clock_gettime");
				fftw_destroy_plan(plan);
				fftw_free(data);
				return 1;
			}
			elapsed = (finish.tv_sec - start.tv_sec)
				+ (finish.tv_nsec - start.tv_nsec) * 1e-9;
			total += elapsed;
			executions++;
		} while (total < 0.2 && executions < 10000);
		printf("Sample %d: %.9f seconds per FFT (%d executions)\n",
			   iteration + 1, total / executions, executions);
	}
	fftw_destroy_plan(plan);
	fftw_free(data);
	return 0;
}

int main(void)
{
	setvbuf(stdout, NULL, _IOLBF, 0);
#ifdef KNC_TEST_1D
	if (CheckSize(1024, 1) != 0 || CheckSize(4096, 1) != 0 ||
		CheckSize(65536, 1) != 0 || CheckSize(1048576, 1) != 0)
		return 1;
#else
	if (CheckSize(256, 2) != 0 || CheckSize(512, 2) != 0 ||
		CheckSize(1024, 2) != 0 || CheckSize(2048, 2) != 0)
		return 1;
#endif
	printf("All measured plans passed the impulse and round-trip checks\n");
	return 0;
}
