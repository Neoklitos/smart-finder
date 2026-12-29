#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#include "common/metadata/file_catalogue.h"

static LARGE_INTEGER frequency;


static double current_time_ms(void) {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    return (double)counter.QuadPart * 1000.0 / frequency.QuadPart;
}


static void check_status(FileCatalogueStatus status) {
    if (status != FILE_CATALOGUE_SUCCESS) {
        fprintf(stderr, "Benchmark failed with status: %d\n", (int)status);
        exit(EXIT_FAILURE);
    }
}


static double benchmark_insert(FileCatalogue *catalogue, char names[][32], size_t count) {
    uint32_t ID;

    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(file_catalogue_insert(
            catalogue, names[i], (uint32_t)(i % 100), 4096, 123456, &ID
        ));
    }

    return current_time_ms() - start;
}


static double benchmark_get(FileCatalogue *catalogue, char names[][32], size_t count) {
    uint32_t ID;

    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(file_catalogue_get(catalogue, names[i], (uint32_t)(i % 100), &ID));
    }

    return current_time_ms() - start;
}


static double benchmark_get_record(FileCatalogue *catalogue, size_t count) {
    FileRecord record;

    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(file_catalogue_get_record(catalogue, (uint32_t)i, &record));
    }

    return current_time_ms() - start;
}


static double benchmark_update(FileCatalogue *catalogue, size_t count) {
    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(file_catalogue_update(catalogue, (uint32_t)i, 8192, 654321));
    }

    return current_time_ms() - start;
}


static double benchmark_remove(FileCatalogue *catalogue, char names[][32], size_t count) {
    double start = current_time_ms();

    for (size_t i = 0; i < count; i++) {
        check_status(file_catalogue_remove(catalogue, names[i], (uint32_t)(i % 100)));
    }

    return current_time_ms() - start;
}


static double benchmark_remove_files(FileCatalogue *catalogue, uint32_t directory_id) {
    double start = current_time_ms();

    check_status(file_catalogue_remove_files(catalogue, directory_id));

    return current_time_ms() - start;
}


static void run_benchmark(size_t count) {
    char (*names)[32] = malloc(count * sizeof(*names));

    if (names == NULL) {
        fprintf(stderr, "Failed to allocate benchmark filenames\n");
        exit(EXIT_FAILURE);
    }

    // Generate filenames before timing
    for (size_t i = 0; i < count; i++) {
        snprintf(names[i], sizeof(names[i]), "file_%zu.txt", i);
    }

    FileCatalogue *catalogue = NULL;

    // Dynamic growth
    check_status(file_catalogue_create(&catalogue, 1));

    double dynamic_time = benchmark_insert(catalogue, names, count);
    size_t final_capacity = catalogue->key_to_ID->capacity;

    double get_time = benchmark_get(catalogue, names, count);
    double get_record_time = benchmark_get_record(catalogue, count);
    double update_time = benchmark_update(catalogue, count);
    double remove_time = benchmark_remove(catalogue, names, count);
    double reinsert_time = benchmark_insert(catalogue, names, count);

    double remove_files_time = benchmark_remove_files(catalogue, 0);

    check_status(file_catalogue_destroy(&catalogue));

    // Preallocated catalogue
    check_status(file_catalogue_create(&catalogue, final_capacity));

    double preallocated_time = benchmark_insert(catalogue, names, count);

    check_status(file_catalogue_destroy(&catalogue));

    printf("%-12zu %-14.4f %-14.4f %-14.4f %-14.4f %-14.4f %-14.4f %-14.4f %-14.4f\n",
        count,
        dynamic_time,
        preallocated_time,
        get_time,
        get_record_time,
        update_time,
        remove_time,
        reinsert_time,
        remove_files_time
    );

    free(names);
}


int main(void) {
    if (!QueryPerformanceFrequency(&frequency)) {
        fprintf(stderr, "Failed to initialize performance counter\n");
        return EXIT_FAILURE;
    }

    size_t sizes[] = {1000, 10000, 100000, 1000000};

    printf("File catalogue benchmark (times in ms)\n\n");

    printf("%-12s %-14s %-14s %-14s %-14s %-14s %-14s %-14s %-14s\n",
        "Files",
        "Dynamic",
        "Preallocated",
        "Get ID",
        "Get record",
        "Update",
        "Remove",
        "Reinsert",
        "Remove dir"
    );

    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        run_benchmark(sizes[i]);
    }

    return 0;
}