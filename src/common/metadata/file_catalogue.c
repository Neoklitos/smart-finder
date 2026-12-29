#include "common/metadata/file_catalogue.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <inttypes.h>

static FileCatalogueStatus convert_da_status(DynamicArrayStatus status) {
    switch (status) {
        case DYNAMIC_ARRAY_SUCCESS:
            return FILE_CATALOGUE_SUCCESS;
        case DYNAMIC_ARRAY_MEMORY_ALLOCATION_FAILED:
            return FILE_CATALOGUE_MEMORY_ALLOCATION_FAILED;
        case DYNAMIC_ARRAY_INVALID_ARGUMENT:
            return FILE_CATALOGUE_INVALID_ARGUMENT;
        case DYNAMIC_ARRAY_INTEGER_OVERFLOW:
            return FILE_CATALOGUE_INTEGER_OVERFLOW;
        case DYNAMIC_ARRAY_INDEX_OUT_OF_BOUNDS:
            return FILE_CATALOGUE_NOT_FOUND;
        default:
            return FILE_CATALOGUE_UNKNOWN_ERROR;
    }
}


static FileCatalogueStatus convert_ht_status(HashTableStatus status) {
    switch (status) {
        case HASH_TABLE_SUCCESS:
            return FILE_CATALOGUE_SUCCESS;
        case HASH_TABLE_MEMORY_ALLOCATION_FAILED:
            return FILE_CATALOGUE_MEMORY_ALLOCATION_FAILED;
        case HASH_TABLE_INVALID_ARGUMENT:
            return FILE_CATALOGUE_INVALID_ARGUMENT;
        case HASH_TABLE_INTEGER_OVERFLOW:
            return FILE_CATALOGUE_INTEGER_OVERFLOW;
        case HASH_TABLE_KEY_NOT_FOUND:
            return FILE_CATALOGUE_NOT_FOUND;
        default:
            return FILE_CATALOGUE_UNKNOWN_ERROR;
    }
}


static FileCatalogueStatus construct_key(char **key, const char *file_name, uint32_t directory_id) {
    if(key == NULL) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    *key = NULL;

    if(file_name == NULL || file_name[0] == '\0') {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    int length = snprintf(NULL, 0, "%" PRIu32 ":%s", directory_id, file_name);
    if(length < 0) {
        return FILE_CATALOGUE_UNKNOWN_ERROR;
    }

    size_t key_len = (size_t)length + 1;

    *key = malloc(key_len);
    if(*key == NULL) {
        return FILE_CATALOGUE_MEMORY_ALLOCATION_FAILED;
    }

    if(snprintf(*key, key_len, "%" PRIu32 ":%s", directory_id, file_name) != length) {
        free(*key);
        *key = NULL;
        return FILE_CATALOGUE_UNKNOWN_ERROR;
    }

    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_create(FileCatalogue **file_catalogue, size_t initial_capacity) {
    if (file_catalogue == NULL) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    *file_catalogue = NULL;

    if (initial_capacity == 0) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    *file_catalogue = malloc(sizeof(FileCatalogue));

    if (*file_catalogue == NULL) {
        return FILE_CATALOGUE_MEMORY_ALLOCATION_FAILED;
    }

    DynamicArrayStatus da_status = dynamic_array_create(
        &(*file_catalogue)->records,
        sizeof(FileRecord),
        initial_capacity
    );

    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        free(*file_catalogue);
        *file_catalogue = NULL;
        return convert_da_status(da_status);
    }

    HashTableStatus ht_status = hash_table_create(
        &(*file_catalogue)->key_to_ID,
        initial_capacity
    );

    if (ht_status != HASH_TABLE_SUCCESS) {
        dynamic_array_destroy(&(*file_catalogue)->records);
        free(*file_catalogue);
        *file_catalogue = NULL;
        return convert_ht_status(ht_status);
    }

    da_status = dynamic_array_create(
        &(*file_catalogue)->free_IDs,
        sizeof(uint32_t),
        initial_capacity
    );

    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        hash_table_destroy(&(*file_catalogue)->key_to_ID);
        dynamic_array_destroy(&(*file_catalogue)->records);
        free(*file_catalogue);
        *file_catalogue = NULL;
        return convert_da_status(da_status);
    }

    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_destroy(FileCatalogue **file_catalogue) {
    if (file_catalogue == NULL || *file_catalogue == NULL) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    FileRecord record;

    for (size_t i = 0; i < (*file_catalogue)->records->size; i++) {
        DynamicArrayStatus da_status = dynamic_array_get(
            (*file_catalogue)->records, i, &record
        );

        if (da_status != DYNAMIC_ARRAY_SUCCESS) {
            continue;
        }

        if (record.active) {
            free(record.name);
        }
    }

    dynamic_array_destroy(&(*file_catalogue)->free_IDs);
    hash_table_destroy(&(*file_catalogue)->key_to_ID);
    dynamic_array_destroy(&(*file_catalogue)->records);

    free(*file_catalogue);
    *file_catalogue = NULL;

    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_insert(FileCatalogue *catalogue, const char *file_name, uint32_t directory_id, uint64_t size, uint64_t last_modified, uint32_t *out_id) {
    if (catalogue == NULL || file_name == NULL || file_name[0] == '\0' || out_id == NULL) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    char *key;
    FileCatalogueStatus construct_key_status = construct_key(&key, file_name, directory_id);
    if (construct_key_status != FILE_CATALOGUE_SUCCESS) {
        return construct_key_status;
    }

    size_t existing_ID;

    HashTableStatus ht_status = hash_table_get(catalogue->key_to_ID, key, &existing_ID);

    if (ht_status == HASH_TABLE_SUCCESS) {
        free(key);
        if(existing_ID > UINT32_MAX) {
            return FILE_CATALOGUE_INTEGER_OVERFLOW;
        }
        *out_id = (uint32_t)existing_ID;
        return FILE_CATALOGUE_SUCCESS;
    }

    if (ht_status != HASH_TABLE_KEY_NOT_FOUND) {
        free(key);
        return convert_ht_status(ht_status);
    }

    uint32_t new_ID;

    if(catalogue->free_IDs->size > 0) {
        DynamicArrayStatus da_status = dynamic_array_get(catalogue->free_IDs, catalogue->free_IDs->size - 1, &new_ID);
        if (da_status != DYNAMIC_ARRAY_SUCCESS) {
            free(key);
            return convert_da_status(da_status);
        }
    } 
    else {
        if (catalogue->records->size > UINT32_MAX) {
            free(key);
            return FILE_CATALOGUE_INTEGER_OVERFLOW;
        }
        new_ID = (uint32_t)catalogue->records->size;
    }

    FileRecord new_record;
    new_record.active = true;
    new_record.directory_id = directory_id;
    new_record.size = size;
    new_record.last_modified = last_modified;

    size_t name_size = strlen(file_name) + 1;

    new_record.name = malloc(name_size);
    if (new_record.name == NULL) {
        free(key);
        return FILE_CATALOGUE_MEMORY_ALLOCATION_FAILED;
    }
    memcpy(new_record.name, file_name, name_size);

    ht_status = hash_table_insert(catalogue->key_to_ID, key, new_ID);
    if (ht_status != HASH_TABLE_SUCCESS) {
        free(new_record.name);
        free(key);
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
        hash_table_remove(catalogue->key_to_ID, key);
        free(new_record.name);
        free(key);
        return convert_da_status(da_status);
    }

    // Remove the reused ID from the free list
    if (reusing_ID) {
        uint32_t removed_ID;
        dynamic_array_pop(catalogue->free_IDs, &removed_ID);
    }

    free(key);
    *out_id = new_ID;
    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_get(const FileCatalogue *file_catalogue, const char *file_name, uint32_t directory_id, uint32_t *out_ID) {
    if (file_catalogue == NULL || file_name == NULL || out_ID == NULL || file_name[0] == '\0') {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    char *key;
    FileCatalogueStatus status = construct_key(&key, file_name, directory_id);
    if (status != FILE_CATALOGUE_SUCCESS) {
        return status;
    }

    size_t new_ID;
    HashTableStatus ht_status = hash_table_get(file_catalogue->key_to_ID, key, &new_ID);
    free(key);

    if (ht_status == HASH_TABLE_SUCCESS) {
        if(new_ID > UINT32_MAX)
            return FILE_CATALOGUE_INTEGER_OVERFLOW;
        *out_ID = (uint32_t)new_ID;
        return FILE_CATALOGUE_SUCCESS;
    }

    return convert_ht_status(ht_status);
}


FileCatalogueStatus file_catalogue_get_record(const FileCatalogue *file_catalogue, uint32_t ID, FileRecord *out_record) {
    if (file_catalogue == NULL || out_record == NULL) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    if (ID >= file_catalogue->records->size) {
        return FILE_CATALOGUE_NOT_FOUND;
    }

    DynamicArrayStatus da_status = dynamic_array_get(file_catalogue->records, ID, out_record);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    if (!out_record->active) {
        return FILE_CATALOGUE_NOT_FOUND;
    }

    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_remove(FileCatalogue *file_catalogue, const char *file_name, uint32_t directory_id) {
    if (file_catalogue == NULL || file_name == NULL || file_name[0] == '\0') {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    uint32_t ID;
    FileCatalogueStatus fc_status = file_catalogue_get(file_catalogue, file_name, directory_id, &ID);
    if (fc_status != FILE_CATALOGUE_SUCCESS) {
        return fc_status;
    }

    FileRecord record;
    DynamicArrayStatus da_status = dynamic_array_get(file_catalogue->records, ID, &record);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    if (!record.active) {
        return FILE_CATALOGUE_NOT_FOUND;
    }

    da_status = dynamic_array_append(file_catalogue->free_IDs, &ID);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    char *key;
    FileCatalogueStatus status = construct_key(&key, file_name, directory_id);
    if (status != FILE_CATALOGUE_SUCCESS) {
        uint32_t removed_ID;
        dynamic_array_pop(file_catalogue->free_IDs, &removed_ID);
        return status;
    }

    HashTableStatus ht_status = hash_table_remove(file_catalogue->key_to_ID, key);
    free(key);
    if (ht_status != HASH_TABLE_SUCCESS) {
        uint32_t removed_ID;
        dynamic_array_pop(file_catalogue->free_IDs, &removed_ID);
        return convert_ht_status(ht_status);
    }

    free(record.name);
    record.active = false;
    record.name = NULL;

    dynamic_array_set(file_catalogue->records, ID, &record);

    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_update(FileCatalogue *file_catalogue, uint32_t file_ID, uint64_t new_size, uint64_t new_last_modified) {
    FileRecord out_record;
    FileCatalogueStatus status = file_catalogue_get_record(file_catalogue, file_ID, &out_record);
    if (status != FILE_CATALOGUE_SUCCESS) {
        return status;
    }

    out_record.size = new_size;
    out_record.last_modified = new_last_modified;

    DynamicArrayStatus da_status = dynamic_array_set(file_catalogue->records, file_ID, &out_record);
    if (da_status != DYNAMIC_ARRAY_SUCCESS) {
        return convert_da_status(da_status);
    }

    return FILE_CATALOGUE_SUCCESS;
}


FileCatalogueStatus file_catalogue_remove_files(FileCatalogue *file_catalogue, uint32_t directory_id) {
    if (file_catalogue == NULL) {
        return FILE_CATALOGUE_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < file_catalogue->records->size; i++) {
        FileRecord record;
        DynamicArrayStatus da_status = dynamic_array_get(file_catalogue->records, i, &record);
        if (da_status != DYNAMIC_ARRAY_SUCCESS) {
            return convert_da_status(da_status);
        }

        if (record.active && record.directory_id == directory_id) {
            FileCatalogueStatus status = file_catalogue_remove(file_catalogue, record.name, directory_id);
            if (status != FILE_CATALOGUE_SUCCESS) {
                return status;
            }
        }
    }

    return FILE_CATALOGUE_SUCCESS;
}