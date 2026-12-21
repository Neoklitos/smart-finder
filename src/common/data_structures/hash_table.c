#include "common/data_structures/hash_table.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static uint64_t hash_function(const char *key) {
    const uint64_t basis = 14695981039346656037ULL;
    const uint64_t prime = 1099511628211;

    uint64_t hash = basis;
    while(*key != '\0') {
        hash ^= (unsigned char)(*key);
        hash *= prime;
        key++;
    }
    return hash;
}

static HashTableStatus linear_probing(const HashTable *hash_table, const char *key, size_t *index) {
    if (hash_table == NULL || key == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    if (index == NULL || *index >= hash_table->capacity) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    size_t first_deleted = SIZE_MAX;

    for (size_t i = 0; i < hash_table->capacity; i++) {

        if (hash_table->entries[*index].state == HASH_ENTRY_OCCUPIED) {
            if (strcmp(hash_table->entries[*index].key, key) == 0) {
                return HASH_TABLE_SUCCESS;
            }
        }

        else if (hash_table->entries[*index].state == HASH_ENTRY_DELETED) {
            if (first_deleted == SIZE_MAX) {
                first_deleted = *index;
            }
        }

        else if (hash_table->entries[*index].state == HASH_ENTRY_EMPTY) {
            if (first_deleted != SIZE_MAX) {
                *index = first_deleted;
            }

            return HASH_TABLE_SUCCESS;
        }

        *index = (*index + 1) % hash_table->capacity;
    }

    // Entire table examined, but a deleted slot is available
    if (first_deleted != SIZE_MAX) {
        *index = first_deleted;
        return HASH_TABLE_SUCCESS;
    }

    return HASH_TABLE_FULL;
}
    

HashTableStatus hash_table_create(HashTable **hash_table, size_t capacity) {
    if(hash_table == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    } // Invalid pointer to HashTable

    *hash_table = NULL;

    if (capacity == 0) {
        return HASH_TABLE_INVALID_ARGUMENT;
    } // Invalid capacity

    if (capacity > SIZE_MAX / sizeof(HashTableEntry)) {
        return HASH_TABLE_INTEGER_OVERFLOW;
    } // Check for integer overflow in memory allocation

    
    *hash_table = malloc(sizeof(HashTable));
    if (*hash_table == NULL) {
        return HASH_TABLE_MEMORY_ALLOCATION_FAILED;
    }

    (*hash_table)->entries = calloc(capacity, sizeof(HashTableEntry));
    if ((*hash_table)->entries == NULL) {
        free(*hash_table);
        *hash_table = NULL;
        return HASH_TABLE_MEMORY_ALLOCATION_FAILED;
    }

    (*hash_table)->capacity = capacity;
    (*hash_table)->size = 0;
    (*hash_table)->deleted_count = 0;

    return HASH_TABLE_SUCCESS;
}


HashTableStatus hash_table_destroy(HashTable **hash_table) {
    if(hash_table == NULL || *hash_table == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < (*hash_table)->capacity; i++) {
        if ((*hash_table)->entries[i].state == HASH_ENTRY_OCCUPIED) {
            free((*hash_table)->entries[i].key);
        }
    }
    
    free((*hash_table)->entries);
    free(*hash_table);

    *hash_table = NULL;
    
    return HASH_TABLE_SUCCESS;
}


HashTableStatus hash_table_insert(HashTable *hash_table, const char *key, size_t value) {
    if (hash_table == NULL || key == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    uint64_t hash = hash_function(key);
    size_t index = hash % hash_table->capacity;

    HashTableStatus linear_probing_status = linear_probing(hash_table, key, &index);

    if (linear_probing_status != HASH_TABLE_SUCCESS &&
        linear_probing_status != HASH_TABLE_FULL) {
        return linear_probing_status;
    }

    // Update an existing key
    if (linear_probing_status == HASH_TABLE_SUCCESS &&
        hash_table->entries[index].state == HASH_ENTRY_OCCUPIED) {
        hash_table->entries[index].value = value;
        return HASH_TABLE_SUCCESS;
    }

    size_t new_capacity = 0;

    // Calculate the 70% threshold without floating-point arithmetic
    size_t threshold = (hash_table->capacity / 10) * 7
                     + (hash_table->capacity % 10) * 7 / 10;

    // Expand if the actual load factor would exceed 70%
    if (linear_probing_status == HASH_TABLE_FULL ||
        hash_table->size + 1 > threshold) {

        if (hash_table->capacity > SIZE_MAX / 2) {
            return HASH_TABLE_INTEGER_OVERFLOW;
        }

        new_capacity = hash_table->capacity * 2;
    }

    // Rehash at the same capacity if the effective load factor exceeds 70%
    else {
        size_t used_slots = hash_table->size + hash_table->deleted_count;

        if (hash_table->entries[index].state == HASH_ENTRY_EMPTY) {
            used_slots++;
        }

        if (used_slots > threshold) {
            new_capacity = hash_table->capacity;
        }
    }

    // Perform resizing or rehashing if necessary
    if (new_capacity != 0) {
        HashTableStatus resize_status = hash_table_resize(hash_table, new_capacity);

        if (resize_status != HASH_TABLE_SUCCESS) {
            return resize_status;
        }

        index = hash % hash_table->capacity;

        linear_probing_status = linear_probing(hash_table, key, &index);

        if (linear_probing_status != HASH_TABLE_SUCCESS) {
            return linear_probing_status;
        }
    }

    size_t key_size = strlen(key) + 1;

    hash_table->entries[index].key = malloc(key_size);
    if (hash_table->entries[index].key == NULL) {
        return HASH_TABLE_MEMORY_ALLOCATION_FAILED;
    }

    memcpy(hash_table->entries[index].key, key, key_size);

    // Reusing a deleted slot
    if (hash_table->entries[index].state == HASH_ENTRY_DELETED) {
        hash_table->deleted_count--;
    }

    hash_table->entries[index].value = value;
    hash_table->entries[index].state = HASH_ENTRY_OCCUPIED;
    hash_table->size++;

    return HASH_TABLE_SUCCESS;
}


HashTableStatus hash_table_get(const HashTable *hash_table, const char *key, size_t *value) {
    if (hash_table == NULL || key == NULL || value == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    uint64_t hash = hash_function(key);
    size_t index = hash % hash_table->capacity;

    HashTableStatus linear_probing_status = linear_probing(hash_table, key, &index);

    if (linear_probing_status == HASH_TABLE_FULL) {
        return HASH_TABLE_KEY_NOT_FOUND;
    }

    if (linear_probing_status != HASH_TABLE_SUCCESS) {
        return linear_probing_status;
    }

    if (hash_table->entries[index].state != HASH_ENTRY_OCCUPIED) {
        return HASH_TABLE_KEY_NOT_FOUND;
    }

    *value = hash_table->entries[index].value;

    return HASH_TABLE_SUCCESS;
}


HashTableStatus hash_table_resize(HashTable *hash_table, size_t new_capacity) {
    if (hash_table == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    if (new_capacity == 0 || new_capacity < hash_table->capacity) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    if (new_capacity > SIZE_MAX / sizeof(HashTableEntry)) {
        return HASH_TABLE_INTEGER_OVERFLOW;
    }

    HashTableEntry *new_entries = calloc(new_capacity, sizeof(HashTableEntry));
    if (new_entries == NULL) {
        return HASH_TABLE_MEMORY_ALLOCATION_FAILED;
    }

    // Temporary hash table for rehashing
    HashTable new_table = {
        .entries = new_entries,
        .capacity = new_capacity,
        .size = 0,
        .deleted_count = 0
    };

    for (size_t i = 0; i < hash_table->capacity; i++) {
        if (hash_table->entries[i].state == HASH_ENTRY_OCCUPIED) {

            uint64_t hash = hash_function(hash_table->entries[i].key);
            size_t index = hash % new_capacity;

            HashTableStatus status = linear_probing(
                &new_table, hash_table->entries[i].key, &index
            );

            if (status != HASH_TABLE_SUCCESS) {
                free(new_entries);
                return status;
            }

            new_table.entries[index] = hash_table->entries[i];
            new_table.size++;
        }
    }

    // Replace the old entries array
    free(hash_table->entries);

    hash_table->entries = new_table.entries;
    hash_table->capacity = new_table.capacity;
    hash_table->size = new_table.size;
    hash_table->deleted_count = new_table.deleted_count;

    return HASH_TABLE_SUCCESS;
}


HashTableStatus hash_table_remove(HashTable *hash_table, const char *key) {
    if (hash_table == NULL || key == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    uint64_t hash = hash_function(key);
    size_t index = hash % hash_table->capacity;

    HashTableStatus status = linear_probing(hash_table, key, &index);

    if (status == HASH_TABLE_FULL) {
        return HASH_TABLE_KEY_NOT_FOUND;
    }

    if (status != HASH_TABLE_SUCCESS) {
        return status;
    }

    if (hash_table->entries[index].state != HASH_ENTRY_OCCUPIED) {
        return HASH_TABLE_KEY_NOT_FOUND;
    }

    free(hash_table->entries[index].key);
    hash_table->entries[index].key = NULL;
    hash_table->entries[index].state = HASH_ENTRY_DELETED;

    hash_table->size--;
    hash_table->deleted_count++;

    return HASH_TABLE_SUCCESS;
}


HashTableStatus hash_table_clear(HashTable *hash_table) {
    if (hash_table == NULL) {
        return HASH_TABLE_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < hash_table->capacity; i++) {
        if (hash_table->entries[i].state == HASH_ENTRY_OCCUPIED) {
            free(hash_table->entries[i].key);
        }

        hash_table->entries[i].key = NULL;
        hash_table->entries[i].state = HASH_ENTRY_EMPTY;
    }

    hash_table->size = 0;
    hash_table->deleted_count = 0;

    return HASH_TABLE_SUCCESS;
}
