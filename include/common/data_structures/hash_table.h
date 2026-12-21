#ifndef SMARTFINDER_HASH_TABLE_H
#define SMARTFINDER_HASH_TABLE_H

#include <stddef.h>

typedef enum {
    HASH_TABLE_SUCCESS,
    HASH_TABLE_INVALID_ARGUMENT,
    HASH_TABLE_MEMORY_ALLOCATION_FAILED,
    HASH_TABLE_KEY_NOT_FOUND,
    HASH_TABLE_INTEGER_OVERFLOW,
    HASH_TABLE_FULL
} HashTableStatus;

typedef enum {
    HASH_ENTRY_EMPTY,
    HASH_ENTRY_OCCUPIED,
    HASH_ENTRY_DELETED
} HashTableEntryState;

typedef struct {
    char *key;          // Pointer to the key string
    size_t value;          // Integer value associated with the key
    HashTableEntryState state;  // State of the entry
} HashTableEntry;

typedef struct {
    HashTableEntry *entries;  // Pointer to the array of hash table entries
    size_t capacity;          // Maximum number of entries in the hash table
    size_t size;              // Current number of occupied entries in the hash table
    size_t deleted_count;     // Current number of deleted entries in the hash table
} HashTable;


HashTableStatus hash_table_create(HashTable **hash_table, size_t capacity);
HashTableStatus hash_table_destroy(HashTable **hash_table);
HashTableStatus hash_table_insert(HashTable *hash_table, const char *key, size_t value);
HashTableStatus hash_table_get(const HashTable *hash_table, const char *key, size_t *value);
HashTableStatus hash_table_resize(HashTable *hash_table, size_t new_capacity);
HashTableStatus hash_table_remove(HashTable *hash_table, const char *key);
HashTableStatus hash_table_clear(HashTable *hash_table);


#endif