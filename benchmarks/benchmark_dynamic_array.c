#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "common/data_structures/dynamic_array.h"

#define RUNS 10

double benchmark_append(size_t count, size_t capacity) {
    DynamicArray *arr = NULL;

    if (dynamic_array_create(&arr, sizeof(int), capacity) != DYNAMIC_ARRAY_SUCCESS) {
        return -1.0;
    }

    LARGE_INTEGER start, end, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);

    for (size_t i = 0; i < count; i++) {
        int value = (int)i;

        if (dynamic_array_append(arr, &value) != DYNAMIC_ARRAY_SUCCESS) {
            dynamic_array_destroy(&arr);
            return -1.0;
        }
    }

    QueryPerformanceCounter(&end);

    double elapsed = (double)(end.QuadPart - start.QuadPart)
                     / frequency.QuadPart * 1000.0;

    dynamic_array_destroy(&arr);

    return elapsed;
}

int compare_times(const void *a, const void *b) {
    double x = *(const double *)a;
    double y = *(const double *)b;

    return (x > y) - (x < y);
}

double median(double times[]) {
    qsort(times, RUNS, sizeof(double), compare_times);

    return (times[RUNS / 2 - 1] + times[RUNS / 2]) / 2.0;
}

int main(void) {
    size_t sizes[] = {1000, 10000, 100000, 1000000, 10000000};
    size_t num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    printf("%-12s %-20s %-20s\n",
           "Elements", "Dynamic (ms)", "Preallocated (ms)");

    for (size_t i = 0; i < num_sizes; i++) {
        double dynamic_times[RUNS];
        double preallocated_times[RUNS];

        for (int j = 0; j < RUNS; j++) {
            dynamic_times[j] = benchmark_append(sizes[i], 1);
            preallocated_times[j] = benchmark_append(sizes[i], sizes[i]);

            if (dynamic_times[j] < 0 || preallocated_times[j] < 0) {
                printf("Benchmark failed.\n");
                return 1;
            }
        }

        printf("%-12zu %-20.4f %-20.4f\n",
               sizes[i],
               median(dynamic_times),
               median(preallocated_times));
    }

    return 0;
}