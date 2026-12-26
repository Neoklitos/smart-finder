#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#include "common/metadata/directory_catalogue.h"

static LARGE_INTEGER frequency;


static double current_time_ms(void) {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    return (double)counter.QuadPart * 1000.0 / frequency.QuadPart;
}


static void check_status(DirectoryCatalogueStatus status) {
    if (status != DIRECTORY_CATALOGUE_SUCCESS) {
        fprintf(stderr, "Benchmark failed with status: %d\n", (int)status);
        exit(EXIT_FAILURE);
    }
}


static double benchmark_insert(DirectoryCatalogue *catalogue, char paths[][64], size_t count) {
    uint32_t ID;

    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(directory_catalogue_insert(catalogue, paths[i], &ID));
    }

    return current_time_ms() - start;
}


static double benchmark_get(DirectoryCatalogue *catalogue, char paths[][64], size_t count) {
    uint32_t ID;

    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(directory_catalogue_get(catalogue, paths[i], &ID));
    }

    return current_time_ms() - start;
}


static double benchmark_get_path(DirectoryCatalogue *catalogue, size_t count) {
    const char *path;

    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(directory_catalogue_get_path(catalogue, (uint32_t)i, &path));
    }

    return current_time_ms() - start;
}


static double benchmark_remove(DirectoryCatalogue *catalogue, char paths[][64], size_t count) {
    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(directory_catalogue_remove(catalogue, paths[i]));
    }

    return current_time_ms() - start;
}


static void run_benchmark(size_t count) {
    char (*paths)[64] = malloc(count * sizeof(*paths));

    if (paths == NULL) {
        fprintf(stderr, "Failed to allocate benchmark paths\n");
        exit(EXIT_FAILURE);
    }

    // Generate paths before timing
    for (size_t i = 0; i < count; i++) {
        snprintf(paths[i], sizeof(paths[i]), "C:\\Directories\\Directory_%zu", i);
    }

    DirectoryCatalogue *catalogue = NULL;

    // Dynamic growth
    check_status(directory_catalogue_create(&catalogue, 1));

    double dynamic_time = benchmark_insert(catalogue, paths, count);
    size_t final_capacity = catalogue->path_to_ID->capacity;

    double get_time = benchmark_get(catalogue, paths, count);
    double get_path_time = benchmark_get_path(catalogue, count);
    double remove_time = benchmark_remove(catalogue, paths, count);
    double reinsert_time = benchmark_insert(catalogue, paths, count);

    check_status(directory_catalogue_destroy(&catalogue));

    // Preallocated catalogue
    check_status(directory_catalogue_create(&catalogue, final_capacity));

    double preallocated_time = benchmark_insert(catalogue, paths, count);

    check_status(directory_catalogue_destroy(&catalogue));

    printf("%-12zu %-14.4f %-14.4f %-14.4f %-14.4f %-14.4f %-14.4f\n",
        count,
        dynamic_time,
        preallocated_time,
        get_time,
        get_path_time,
        remove_time,
        reinsert_time
    );

    free(paths);
}


int main(void) {
    if (!QueryPerformanceFrequency(&frequency)) {
        fprintf(stderr, "Failed to initialize performance counter\n");
        return EXIT_FAILURE;
    }

    size_t sizes[] = {1000, 10000, 100000, 1000000};

    printf("Directory catalogue benchmark (times in ms)\n\n");

    printf("%-12s %-14s %-14s %-14s %-14s %-14s %-14s\n",
        "Directories",
        "Dynamic",
        "Preallocated",
        "Get ID",
        "Get path",
        "Remove",
        "Reinsert"
    );

    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        run_benchmark(sizes[i]);
    }

    return 0;
}