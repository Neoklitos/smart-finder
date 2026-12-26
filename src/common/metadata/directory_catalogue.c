#include "common/metadata/directory_catalogue.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

static DirectoryCatalogueStatus convert_da_status(DynamicArrayStatus status) {
    switch (status) {
        case DYNAMIC_ARRAY_SUCCESS:
            return DIRECTORY_CATALOGUE_SUCCESS;
        case DYNAMIC_ARRAY_MEMORY_ALLOCATION_FAILED:
            return DIRECTORY_CATALOGUE_MEMORY_ALLOCATION_FAILED;
        case DYNAMIC_ARRAY_INVALID_ARGUMENT:
            return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
        case DYNAMIC_ARRAY_INTEGER_OVERFLOW:
            return DIRECTORY_CATALOGUE_INTEGER_OVERFLOW;
        case DYNAMIC_ARRAY_INDEX_OUT_OF_BOUNDS:
            return DIRECTORY_CATALOGUE_NOT_FOUND;
        default:
            return DIRECTORY_CATALOGUE_UNKNOWN_ERROR;
    }
}


static DirectoryCatalogueStatus convert_ht_status(HashTableStatus status) {
    switch (status) {
        case HASH_TABLE_SUCCESS:
            return DIRECTORY_CATALOGUE_SUCCESS;
        case HASH_TABLE_MEMORY_ALLOCATION_FAILED:
            return DIRECTORY_CATALOGUE_MEMORY_ALLOCATION_FAILED;
        case HASH_TABLE_INVALID_ARGUMENT:
            return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
        case HASH_TABLE_INTEGER_OVERFLOW:
            return DIRECTORY_CATALOGUE_INTEGER_OVERFLOW;
        case HASH_TABLE_KEY_NOT_FOUND:
            return DIRECTORY_CATALOGUE_NOT_FOUND;
        default:
            return DIRECTORY_CATALOGUE_UNKNOWN_ERROR;
    }
}


DirectoryCatalogueStatus directory_catalogue_create(DirectoryCatalogue **directory_catalogue, size_t initial_capacity) {
    if (directory_catalogue == NULL) {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    *directory_catalogue = NULL;

    if (initial_capacity == 0) {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    *directory_catalogue = malloc(sizeof(DirectoryCatalogue));

    if (*directory_catalogue == NULL) {
        return DIRECTORY_CATALOGUE_MEMORY_ALLOCATION_FAILED;
    }

    DynamicArrayStatus da_status = dynamic_array_create(
        &(*directory_catalogue)->records,
        sizeof(DirectoryRecord),
        initial_capacity
    );

    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        free(*directory_catalogue);
        *directory_catalogue = NULL;
        return convert_da_status(da_status);
    }

    HashTableStatus ht_status = hash_table_create(
        &(*directory_catalogue)->path_to_ID,
        initial_capacity
    );

    if (ht_status != HASH_TABLE_SUCCESS) {
        dynamic_array_destroy(&(*directory_catalogue)->records);
        free(*directory_catalogue);
        *directory_catalogue = NULL;
        return convert_ht_status(ht_status);
    }

    da_status = dynamic_array_create(
        &(*directory_catalogue)->free_IDs,
        sizeof(uint32_t),
        initial_capacity
    );

    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        hash_table_destroy(&(*directory_catalogue)->path_to_ID);
        dynamic_array_destroy(&(*directory_catalogue)->records);
        free(*directory_catalogue);
        *directory_catalogue = NULL;
        return convert_da_status(da_status);
    }

    return DIRECTORY_CATALOGUE_SUCCESS;
}


DirectoryCatalogueStatus directory_catalogue_destroy(DirectoryCatalogue **directory_catalogue) {
    if (directory_catalogue == NULL || *directory_catalogue == NULL) {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    DirectoryRecord record;

    for (size_t i = 0; i < (*directory_catalogue)->records->size; i++) {
        DynamicArrayStatus da_status = dynamic_array_get(
            (*directory_catalogue)->records, i, &record
        );

        if (da_status != DYNAMIC_ARRAY_SUCCESS) {
            continue;
        }

        if (record.active) {
            free(record.path);
        }
    }

    dynamic_array_destroy(&(*directory_catalogue)->free_IDs);
    hash_table_destroy(&(*directory_catalogue)->path_to_ID);
    dynamic_array_destroy(&(*directory_catalogue)->records);

    free(*directory_catalogue);
    *directory_catalogue = NULL;

    return DIRECTORY_CATALOGUE_SUCCESS;
}


DirectoryCatalogueStatus directory_catalogue_insert(DirectoryCatalogue *catalogue, const char *path, uint32_t *out_ID) {
    if (catalogue == NULL || path == NULL || path[0] == '\0' || out_ID == NULL) {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    size_t existing_ID;

    HashTableStatus ht_status = hash_table_get(catalogue->path_to_ID, path, &existing_ID);

    if (ht_status == HASH_TABLE_SUCCESS) {
        if(existing_ID > UINT32_MAX) {
            return DIRECTORY_CATALOGUE_INTEGER_OVERFLOW;
        }
        *out_ID = (uint32_t)existing_ID;
        return DIRECTORY_CATALOGUE_SUCCESS;
    }

    if (ht_status != HASH_TABLE_KEY_NOT_FOUND) {
        return convert_ht_status(ht_status);
    }

    uint32_t new_ID;
    
    if(catalogue->free_IDs->size > 0) {
        DynamicArrayStatus da_status = dynamic_array_get(catalogue->free_IDs, catalogue->free_IDs->size - 1, &new_ID);
        if (da_status != DYNAMIC_ARRAY_SUCCESS) {
            return convert_da_status(da_status);
        }
    } 
    else {
        if (catalogue->records->size > UINT32_MAX) {
            return DIRECTORY_CATALOGUE_INTEGER_OVERFLOW;
        }
        new_ID = (uint32_t)catalogue->records->size;
    }

    DirectoryRecord new_record;
    new_record.active = true;

    size_t path_size = strlen(path) + 1;

    new_record.path = malloc(path_size);
    if (new_record.path == NULL) {
        return DIRECTORY_CATALOGUE_MEMORY_ALLOCATION_FAILED;
    }
    memcpy(new_record.path, path, path_size);

    ht_status = hash_table_insert(catalogue->path_to_ID, path, new_ID);     // Insert the new path and ID into the hash table
    if (ht_status != HASH_TABLE_SUCCESS) {
        free(new_record.path);
        new_record.path = NULL;
        return convert_ht_status(ht_status);
    }

  
    bool reusing_ID = catalogue->free_IDs->size > 0;

    DynamicArrayStatus da_status;

    if (reusing_ID) {
        da_status = dynamic_array_set(catalogue->records, new_ID, &new_record);
    } else {
        da_status = dynamic_array_append(catalogue->records, &new_record);
    }

    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        hash_table_remove(catalogue->path_to_ID, path);
        free(new_record.path);
        return convert_da_status(da_status);
    }

    // Remove the reused ID from the free list
    if (reusing_ID) {
        uint32_t removed_ID;
        dynamic_array_pop(catalogue->free_IDs, &removed_ID);
    }

    *out_ID = new_ID;
    return DIRECTORY_CATALOGUE_SUCCESS;
}


DirectoryCatalogueStatus directory_catalogue_get(const DirectoryCatalogue *catalogue, const char *path, uint32_t *out_ID) {
    if (catalogue == NULL || path == NULL || out_ID == NULL || path[0] == '\0') {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    size_t new_ID;
    HashTableStatus ht_status = hash_table_get(catalogue->path_to_ID, path, &new_ID);
    if (ht_status == HASH_TABLE_SUCCESS) {
        if(new_ID > UINT32_MAX)
            return DIRECTORY_CATALOGUE_INTEGER_OVERFLOW;
        *out_ID = (uint32_t)new_ID;
        return DIRECTORY_CATALOGUE_SUCCESS;
    }

    return convert_ht_status(ht_status);
}


DirectoryCatalogueStatus directory_catalogue_get_path(const DirectoryCatalogue *catalogue, uint32_t ID, const char **out_path) {
    if (catalogue == NULL || out_path == NULL) {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    if (ID >= catalogue->records->size) {
        return DIRECTORY_CATALOGUE_NOT_FOUND;
    }

    DirectoryRecord record;
    DynamicArrayStatus da_status = dynamic_array_get(catalogue->records, ID, &record);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    if (!record.active) {
        return DIRECTORY_CATALOGUE_NOT_FOUND;
    }

    *out_path = record.path;
    return DIRECTORY_CATALOGUE_SUCCESS;
}


DirectoryCatalogueStatus directory_catalogue_remove(DirectoryCatalogue *catalogue, const char *path) {
    if (catalogue == NULL || path == NULL || path[0] == '\0') {
        return DIRECTORY_CATALOGUE_INVALID_ARGUMENT;
    }

    uint32_t ID;
    DirectoryCatalogueStatus dc_status = directory_catalogue_get(catalogue, path, &ID);
    if (dc_status != DIRECTORY_CATALOGUE_SUCCESS) {
        return dc_status;
    }

    DirectoryRecord record;
    DynamicArrayStatus da_status = dynamic_array_get(catalogue->records, ID, &record);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    if (!record.active) {
        return DIRECTORY_CATALOGUE_NOT_FOUND;
    }

    da_status = dynamic_array_append(catalogue->free_IDs, &ID);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    HashTableStatus ht_status = hash_table_remove(catalogue->path_to_ID, path);
    if (ht_status != HASH_TABLE_SUCCESS) {
        uint32_t removed_ID;
        dynamic_array_pop(catalogue->free_IDs, &removed_ID);
        return convert_ht_status(ht_status);
    }

    free(record.path);
    record.active = false;
    record.path = NULL;

    dynamic_array_set(catalogue->records, ID, &record);

    return DIRECTORY_CATALOGUE_SUCCESS;

}