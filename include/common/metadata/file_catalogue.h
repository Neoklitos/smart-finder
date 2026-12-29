#ifndef SMART_FINDER_FILE_CATALOGUE_H
#define SMART_FINDER_FILE_CATALOGUE_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "common/data_structures/dynamic_array.h"
#include "common/data_structures/hash_table.h"

typedef enum {
   FILE_CATALOGUE_SUCCESS,
   FILE_CATALOGUE_INVALID_ARGUMENT,
   FILE_CATALOGUE_NOT_FOUND,
   FILE_CATALOGUE_MEMORY_ALLOCATION_FAILED,
   FILE_CATALOGUE_INTEGER_OVERFLOW,
   FILE_CATALOGUE_UNKNOWN_ERROR
} FileCatalogueStatus;


typedef struct {
    char *name;
    uint32_t directory_id;
    uint64_t size;
    uint64_t last_modified;
    bool active;
} FileRecord;


typedef struct {
    DynamicArray *records;
    HashTable *key_to_ID;
    DynamicArray *free_IDs;
} FileCatalogue;


FileCatalogueStatus file_catalogue_create(FileCatalogue **file_catalogue, size_t initial_capacity);
FileCatalogueStatus file_catalogue_destroy(FileCatalogue **file_catalogue);
FileCatalogueStatus file_catalogue_insert(FileCatalogue *file_catalogue, const char *file_name, uint32_t directory_id, uint64_t size, uint64_t last_modified, uint32_t *out_id);
FileCatalogueStatus file_catalogue_get(const FileCatalogue *file_catalogue, const char *file_name, uint32_t directory_id, uint32_t *out_ID);
FileCatalogueStatus file_catalogue_get_record(const FileCatalogue *file_catalogue, uint32_t ID, FileRecord *out_record);
FileCatalogueStatus file_catalogue_remove(FileCatalogue *file_catalogue, const char *file_name, uint32_t directory_id);
FileCatalogueStatus file_catalogue_update(FileCatalogue *file_catalogue, uint32_t file_ID, uint64_t new_size, uint64_t new_last_modified);
FileCatalogueStatus file_catalogue_remove_files(FileCatalogue *file_catalogue, uint32_t directory_id);

#endif