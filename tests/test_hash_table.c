#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "common/data_structures/hash_table.h"

static void test_create_destroy(void) {
    HashTable *table = NULL;

    assert(hash_table_create(NULL, 8) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_create(&table, 0) == HASH_TABLE_INVALID_ARGUMENT);
    assert(table == NULL);
    assert(hash_table_create(&table, SIZE_MAX) == HASH_TABLE_INTEGER_OVERFLOW);
    assert(table == NULL);

    assert(hash_table_create(&table, 8) == HASH_TABLE_SUCCESS);
    assert(table != NULL && table->entries != NULL);
    assert(table->capacity == 8);
    assert(table->size == 0 && table->deleted_count == 0);

    for (size_t i = 0; i < table->capacity; i++) {
        assert(table->entries[i].state == HASH_ENTRY_EMPTY);
    }

    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
    assert(table == NULL);
    assert(hash_table_destroy(&table) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_destroy(NULL) == HASH_TABLE_INVALID_ARGUMENT);
}


static void test_insert_get(void) {
    HashTable *table = NULL;
    size_t value = 0;
    char key[] = "report";

    assert(hash_table_create(&table, 8) == HASH_TABLE_SUCCESS);

    assert(hash_table_insert(NULL, key, 42) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_insert(table, NULL, 42) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_get(NULL, key, &value) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_get(table, NULL, &value) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_get(table, key, NULL) == HASH_TABLE_INVALID_ARGUMENT);

    assert(hash_table_insert(table, key, 42) == HASH_TABLE_SUCCESS);

    // Verify independent string ownership
    key[0] = 'x';

    assert(hash_table_get(table, "report", &value) == HASH_TABLE_SUCCESS);
    assert(value == 42);
    assert(hash_table_get(table, key, &value) == HASH_TABLE_KEY_NOT_FOUND);

    // Update an existing key
    assert(hash_table_insert(table, "report", 99) == HASH_TABLE_SUCCESS);
    assert(table->size == 1);
    assert(hash_table_get(table, "report", &value) == HASH_TABLE_SUCCESS);
    assert(value == 99);

    // Empty string and zero value
    assert(hash_table_insert(table, "", 0) == HASH_TABLE_SUCCESS);
    assert(hash_table_get(table, "", &value) == HASH_TABLE_SUCCESS);
    assert(value == 0);

    // Maximum representable value
    assert(hash_table_insert(table, "max", SIZE_MAX) == HASH_TABLE_SUCCESS);
    assert(hash_table_get(table, "max", &value) == HASH_TABLE_SUCCESS);
    assert(value == SIZE_MAX);

    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
}


static void test_collisions_and_remove(void) {
    HashTable *table = NULL;
    size_t value = 0;

    assert(hash_table_create(&table, 8) == HASH_TABLE_SUCCESS);

    // All three keys hash to index 6 with capacity 8
    assert(hash_table_insert(table, "g", 1) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "o", 2) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "w", 3) == HASH_TABLE_SUCCESS);
    assert(table->size == 3);

    assert(hash_table_remove(NULL, "o") == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_remove(table, NULL) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_remove(table, "o") == HASH_TABLE_SUCCESS);
    assert(table->size == 2 && table->deleted_count == 1);

    assert(hash_table_remove(table, "o") == HASH_TABLE_KEY_NOT_FOUND);
    assert(hash_table_get(table, "o", &value) == HASH_TABLE_KEY_NOT_FOUND);

    // Search beyond a deleted slot
    assert(hash_table_get(table, "w", &value) == HASH_TABLE_SUCCESS);
    assert(value == 3);

    // Update an existing key beyond a deleted slot
    assert(hash_table_insert(table, "w", 30) == HASH_TABLE_SUCCESS);
    assert(table->size == 2 && table->deleted_count == 1);
    assert(hash_table_get(table, "w", &value) == HASH_TABLE_SUCCESS);
    assert(value == 30);

    // Reuse the deleted slot
    assert(hash_table_insert(table, "o", 20) == HASH_TABLE_SUCCESS);
    assert(table->size == 3 && table->deleted_count == 0);

    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
}


static void test_resize(void) {
    HashTable *table = NULL;
    size_t value = 0;

    assert(hash_table_create(&table, 4) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "a", 1) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "b", 2) == HASH_TABLE_SUCCESS);

    // Updating should not trigger resizing
    assert(hash_table_insert(table, "b", 20) == HASH_TABLE_SUCCESS);
    assert(table->capacity == 4 && table->size == 2);

    // Automatic resizing
    assert(hash_table_insert(table, "c", 3) == HASH_TABLE_SUCCESS);
    assert(table->capacity == 8 && table->size == 3);

    assert(hash_table_resize(NULL, 16) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_resize(table, 0) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_resize(table, 4) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_resize(table, SIZE_MAX) == HASH_TABLE_INTEGER_OVERFLOW);

    // Manual resizing
    assert(hash_table_resize(table, 16) == HASH_TABLE_SUCCESS);
    assert(table->capacity == 16 && table->size == 3);

    assert(hash_table_get(table, "a", &value) == HASH_TABLE_SUCCESS && value == 1);
    assert(hash_table_get(table, "b", &value) == HASH_TABLE_SUCCESS && value == 20);
    assert(hash_table_get(table, "c", &value) == HASH_TABLE_SUCCESS && value == 3);

    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
}


static void test_rehash(void) {
    HashTable *table = NULL;
    size_t value = 0;

    assert(hash_table_create(&table, 8) == HASH_TABLE_SUCCESS);

    assert(hash_table_insert(table, "a", 1) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "b", 2) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "c", 3) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "d", 4) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "e", 5) == HASH_TABLE_SUCCESS);

    assert(hash_table_remove(table, "a") == HASH_TABLE_SUCCESS);
    assert(hash_table_remove(table, "b") == HASH_TABLE_SUCCESS);
    assert(table->size == 3 && table->deleted_count == 2);

    // Effective load factor triggers cleanup without growth
    assert(hash_table_insert(table, "f", 6) == HASH_TABLE_SUCCESS);
    assert(table->capacity == 8);
    assert(table->size == 4 && table->deleted_count == 0);

    assert(hash_table_get(table, "c", &value) == HASH_TABLE_SUCCESS && value == 3);
    assert(hash_table_get(table, "f", &value) == HASH_TABLE_SUCCESS && value == 6);

    // Manual rehashing at the same capacity
    assert(hash_table_remove(table, "c") == HASH_TABLE_SUCCESS);
    assert(hash_table_resize(table, 8) == HASH_TABLE_SUCCESS);
    assert(table->size == 3 && table->deleted_count == 0);

    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
}


static void test_clear(void) {
    HashTable *table = NULL;
    size_t value = 0;

    assert(hash_table_create(&table, 8) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "a", 1) == HASH_TABLE_SUCCESS);
    assert(hash_table_insert(table, "b", 2) == HASH_TABLE_SUCCESS);
    assert(hash_table_remove(table, "a") == HASH_TABLE_SUCCESS);

    assert(hash_table_clear(NULL) == HASH_TABLE_INVALID_ARGUMENT);
    assert(hash_table_clear(table) == HASH_TABLE_SUCCESS);
    assert(table->capacity == 8);
    assert(table->size == 0 && table->deleted_count == 0);

    for (size_t i = 0; i < table->capacity; i++) {
        assert(table->entries[i].state == HASH_ENTRY_EMPTY);
        assert(table->entries[i].key == NULL);
    }

    // Verify that the table remains usable
    assert(hash_table_get(table, "b", &value) == HASH_TABLE_KEY_NOT_FOUND);
    assert(hash_table_insert(table, "a", 10) == HASH_TABLE_SUCCESS);
    assert(table->deleted_count == 0);
    assert(hash_table_get(table, "a", &value) == HASH_TABLE_SUCCESS && value == 10);

    assert(hash_table_clear(table) == HASH_TABLE_SUCCESS);
    assert(hash_table_clear(table) == HASH_TABLE_SUCCESS);
    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
}


static void test_many_entries(void) {
    HashTable *table = NULL;
    char key[32];
    size_t value;

    assert(hash_table_create(&table, 1) == HASH_TABLE_SUCCESS);

    // Insert 1,000 entries
    for (size_t i = 0; i < 1000; i++) {
        snprintf(key, sizeof(key), "key_%zu", i);
        assert(hash_table_insert(table, key, i) == HASH_TABLE_SUCCESS);
    }

    assert(table->size == 1000);

    // Verify all entries
    for (size_t i = 0; i < 1000; i++) {
        snprintf(key, sizeof(key), "key_%zu", i);
        assert(hash_table_get(table, key, &value) == HASH_TABLE_SUCCESS);
        assert(value == i);
    }

    // Remove every second entry
    for (size_t i = 0; i < 1000; i += 2) {
        snprintf(key, sizeof(key), "key_%zu", i);
        assert(hash_table_remove(table, key) == HASH_TABLE_SUCCESS);
    }

    assert(table->size == 500);

    // Verify that deletions have not affected other entries
    for (size_t i = 0; i < 1000; i++) {
        snprintf(key, sizeof(key), "key_%zu", i);

        if (i % 2 == 0) {
            assert(hash_table_get(table, key, &value) == HASH_TABLE_KEY_NOT_FOUND);
        } else {
            assert(hash_table_get(table, key, &value) == HASH_TABLE_SUCCESS);
            assert(value == i);
        }
    }

    assert(hash_table_destroy(&table) == HASH_TABLE_SUCCESS);
}


int main(void) {
    test_create_destroy();
    test_insert_get();
    test_collisions_and_remove();
    test_resize();
    test_rehash();
    test_clear();
    test_many_entries();

    puts("All hash table tests passed.");

    return 0;
}