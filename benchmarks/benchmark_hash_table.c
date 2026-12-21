#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "common/data_structures/hash_table.h"

#define KEY_LENGTH 32

static LARGE_INTEGER frequency;

static LARGE_INTEGER get_time(void) {
    LARGE_INTEGER time;

    if (!QueryPerformanceCounter(&time)) {
        exit(EXIT_FAILURE);
    }

    return time;
}

static double elapsed_ms(LARGE_INTEGER start, LARGE_INTEGER end) {
    return (double)(end.QuadPart - start.QuadPart)
           * 1000.0 / frequency.QuadPart;
}

static void check_status(HashTableStatus actual, HashTableStatus expected) {
    if (actual != expected) {
        fprintf(stderr, "Benchmark failed: status %d, expected %d\n",
                actual, expected);
        exit(EXIT_FAILURE);
    }
}

static void benchmark(size_t count) {
    HashTable *table = NULL;
    LARGE_INTEGER start, end;

    char (*keys)[KEY_LENGTH] = malloc(count * sizeof(*keys));
    char (*missing_keys)[KEY_LENGTH] = malloc(count * sizeof(*missing_keys));

    if (keys == NULL || missing_keys == NULL) {
        free(keys);
        free(missing_keys);
        exit(EXIT_FAILURE);
    }

    // Generate keys before benchmarking
    for (size_t i = 0; i < count; i++) {
        snprintf(keys[i], KEY_LENGTH, "file_%zu", i);
        snprintf(missing_keys[i], KEY_LENGTH, "missing_%zu", i);
    }

    // Dynamic insertion
    check_status(hash_table_create(&table, 16), HASH_TABLE_SUCCESS);

    start = get_time();

    for (size_t i = 0; i < count; i++) {
        check_status(hash_table_insert(table, keys[i], i),
                     HASH_TABLE_SUCCESS);
    }

    end = get_time();

    double dynamic_time = elapsed_ms(start, end);
    size_t final_capacity = table->capacity;
    double load_factor = (double)table->size / table->capacity;

    check_status(hash_table_destroy(&table), HASH_TABLE_SUCCESS);

    // Preallocated insertion
    check_status(hash_table_create(&table, final_capacity),
                 HASH_TABLE_SUCCESS);

    start = get_time();

    for (size_t i = 0; i < count; i++) {
        check_status(hash_table_insert(table, keys[i], i),
                     HASH_TABLE_SUCCESS);
    }

    end = get_time();

    double preallocated_time = elapsed_ms(start, end);

    // Successful lookup
    size_t value;

    start = get_time();

    for (size_t i = 0; i < count; i++) {
        check_status(hash_table_get(table, keys[i], &value),
                     HASH_TABLE_SUCCESS);

        if (value != i) {
            fprintf(stderr, "Incorrect value retrieved\n");
            exit(EXIT_FAILURE);
        }
    }

    end = get_time();

    double lookup_hit_time = elapsed_ms(start, end);

    // Unsuccessful lookup
    start = get_time();

    for (size_t i = 0; i < count; i++) {
        check_status(hash_table_get(table, missing_keys[i], &value),
                     HASH_TABLE_KEY_NOT_FOUND);
    }

    end = get_time();

    double lookup_miss_time = elapsed_ms(start, end);

    // Removal
    start = get_time();

    for (size_t i = 0; i < count; i++) {
        check_status(hash_table_remove(table, keys[i]),
                     HASH_TABLE_SUCCESS);
    }

    end = get_time();

    double remove_time = elapsed_ms(start, end);

    // Print results
    printf("%-10zu %-12zu %-10.2f %-14.4f %-14.4f %-12.4f %-12.4f %-12.4f\n",
           count,
           final_capacity,
           load_factor * 100.0,
           dynamic_time,
           preallocated_time,
           lookup_hit_time,
           lookup_miss_time,
           remove_time);

    check_status(hash_table_destroy(&table), HASH_TABLE_SUCCESS);

    free(keys);
    free(missing_keys);
}

int main(void) {
    if (!QueryPerformanceFrequency(&frequency)) {
        return EXIT_FAILURE;
    }

    printf("Hash table benchmark (times in ms)\n\n");

    printf("%-10s %-12s %-10s %-14s %-14s %-12s %-12s %-12s\n",
           "Entries",
           "Capacity",
           "Load (%)",
           "Dynamic",
           "Preallocated",
           "Lookup hit",
           "Lookup miss",
           "Remove");

    size_t counts[] = {1000, 10000, 100000, 1000000};

    for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++) {
        benchmark(counts[i]);
    }

    return EXIT_SUCCESS;
}