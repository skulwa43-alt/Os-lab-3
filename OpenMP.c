#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define TOTAL_ITERATIONS 100000000LL
#define STUDENT_NUMBER 20
#define BLOCK_SIZE (10 * STUDENT_NUMBER)

double runExperiment(int threadCount) {
    double sum = 0.0;

    omp_set_num_threads(threadCount);

    double startTime = omp_get_wtime();

    #pragma omp parallel for schedule(dynamic, BLOCK_SIZE) reduction(+:sum)
    for (long long k = 0; k < TOTAL_ITERATIONS; ++k) {
        double term = ((k % 2) == 0 ? 1.0 : -1.0) / (2.0 * k + 1.0);
        sum += term;
    }

    double endTime = omp_get_wtime();

    double pi = 4.0 * sum;
    double elapsed = endTime - startTime;

    printf("Threads = %d | PI = %.15f | Time = %.6f sec\n", threadCount, pi, elapsed);

    return elapsed;
}

int main(void) {
    int threadCounts[] = {1, 2, 4, 8, 12, 16};
    int count = sizeof(threadCounts) / sizeof(threadCounts[0]);

    printf("OpenMP version\n");
    printf("TOTAL_ITERATIONS = %lld\n", TOTAL_ITERATIONS);
    printf("STUDENT_NUMBER   = %d\n", STUDENT_NUMBER);
    printf("BLOCK_SIZE       = %d\n\n", BLOCK_SIZE);

    FILE* f = fopen("openmp_results.csv", "w");
    if (!f) {
        fprintf(stderr, "Cannot open openmp_results.csv for writing.\n");
        return 1;
    }

    fprintf(f, "threads,time_sec\n");

    for (int i = 0; i < count; ++i) {
        double t = runExperiment(threadCounts[i]);
        fprintf(f, "%d,%.6f\n", threadCounts[i], t);
    }

    fclose(f);

    printf("\nResults saved to openmp_results.csv\n");
    return 0;
}
