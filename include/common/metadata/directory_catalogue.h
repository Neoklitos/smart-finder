#ifndef SMARTFINDER_DIRECTORY_CATALOGUE_H
#define SMARTFINDER_DIRECTORY_CATALOGUE_H

#include "common/data_structures/dynamic_array.h"
#include "common/data_structures/hash_table.h"
#include <stdbool.h>
#include <stdint.h>


typedef enum {
   DIRECTORY_CATALOGUE_SUCCESS,
   DIRECTORY_CATALOGUE_INVALID_ARGUMENT,
   DIRECTORY_CATALOGUE_NOT_FOUND,
   DIRECTORY_CATALOGUE_MEMORY_ALLOCATION_FAILED,
   DIRECTORY_CATALOGUE_INTEGER_OVERFLOW,
   DIRECTORY_CATALOGUE_UNKNOWN_ERROR
} DirectoryCatalogueStatus;


typedef struct {
    char *path;
    bool active;
} DirectoryRecord;


typedef struct {
    DynamicArray *records;
    HashTable *path_to_ID;
    DynamicArray *free_IDs;
} DirectoryCatalogue;


DirectoryCatalogueStatus directory_catalogue_create(DirectoryCatalogue **catalogue, size_t initial_capacity);
DirectoryCatalogueStatus directory_catalogue_destroy(DirectoryCatalogue **catalogue);
DirectoryCatalogueStatus directory_catalogue_insert(DirectoryCatalogue *catalogue, const char *path, uint32_t *out_ID);
DirectoryCatalogueStatus directory_catalogue_get(const DirectoryCatalogue *catalogue, const char *path, uint32_t *out_ID);
DirectoryCatalogueStatus directory_catalogue_get_path(const DirectoryCatalogue *catalogue, uint32_t ID, const char **out_path);
DirectoryCatalogueStatus directory_catalogue_remove(DirectoryCatalogue *catalogue, const char *path);

#endif