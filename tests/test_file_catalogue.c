#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "common/metadata/file_catalogue.h"


static void test_create_destroy(void) {
    FileCatalogue *catalogue = NULL;

    assert(file_catalogue_create(NULL, 10) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_create(&catalogue, 0) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_create(&catalogue, SIZE_MAX) == FILE_CATALOGUE_INTEGER_OVERFLOW);

    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    assert(catalogue != NULL);
    assert(catalogue->records->size == 0);
    assert(catalogue->key_to_ID->size == 0);
    assert(catalogue->free_IDs->size == 0);

    assert(file_catalogue_destroy(NULL) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
    assert(catalogue == NULL);
    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_INVALID_ARGUMENT);
}


static void test_insert(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 2) == FILE_CATALOGUE_SUCCESS);

    uint32_t ID1, ID2, duplicate_ID;

    assert(file_catalogue_insert(NULL, "report.pdf", 0, 100, 200, &ID1) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_insert(catalogue, NULL, 0, 100, 200, &ID1) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_insert(catalogue, "", 0, 100, 200, &ID1) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_insert(catalogue, "report.pdf", 0, 100, 200, NULL) == FILE_CATALOGUE_INVALID_ARGUMENT);

    // Same filename in different directories
    assert(file_catalogue_insert(catalogue, "report.pdf", 0, 100, 200, &ID1) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_insert(catalogue, "report.pdf", 1, 300, 400, &ID2) == FILE_CATALOGUE_SUCCESS);

    assert(ID1 == 0);
    assert(ID2 == 1);

    // Duplicate insertion
    assert(file_catalogue_insert(catalogue, "report.pdf", 0, 500, 600, &duplicate_ID) == FILE_CATALOGUE_SUCCESS);
    assert(duplicate_ID == ID1);

    assert(catalogue->records->size == 2);
    assert(catalogue->key_to_ID->size == 2);

    // Duplicate insertion must not change existing metadata
    FileRecord record;
    assert(file_catalogue_get_record(catalogue, ID1, &record) == FILE_CATALOGUE_SUCCESS);
    assert(record.size == 100);
    assert(record.last_modified == 200);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_get(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    uint32_t ID, retrieved_ID;

    assert(file_catalogue_insert(catalogue, "notes.txt", 5, 100, 200, &ID) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_get(catalogue, "notes.txt", 5, &retrieved_ID) == FILE_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID);

    assert(file_catalogue_get(catalogue, "notes.txt", 6, &retrieved_ID) == FILE_CATALOGUE_NOT_FOUND);
    assert(file_catalogue_get(catalogue, "unknown.txt", 5, &retrieved_ID) == FILE_CATALOGUE_NOT_FOUND);

    assert(file_catalogue_get(NULL, "notes.txt", 5, &retrieved_ID) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_get(catalogue, NULL, 5, &retrieved_ID) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_get(catalogue, "", 5, &retrieved_ID) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_get(catalogue, "notes.txt", 5, NULL) == FILE_CATALOGUE_INVALID_ARGUMENT);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_get_record(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    uint32_t ID;
    FileRecord record;

    assert(file_catalogue_insert(catalogue, "main.c", 3, 4096, 123456, &ID) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_get_record(catalogue, ID, &record) == FILE_CATALOGUE_SUCCESS);

    assert(strcmp(record.name, "main.c") == 0);
    assert(record.directory_id == 3);
    assert(record.size == 4096);
    assert(record.last_modified == 123456);
    assert(record.active);

    assert(file_catalogue_get_record(catalogue, 100, &record) == FILE_CATALOGUE_NOT_FOUND);
    assert(file_catalogue_get_record(NULL, ID, &record) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_get_record(catalogue, ID, NULL) == FILE_CATALOGUE_INVALID_ARGUMENT);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_remove_and_reuse(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    uint32_t ID1, ID2, ID3, ID4, ID5, retrieved_ID;
    FileRecord record;

    assert(file_catalogue_insert(catalogue, "a.txt", 0, 100, 200, &ID1) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_insert(catalogue, "b.txt", 0, 100, 200, &ID2) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_insert(catalogue, "c.txt", 1, 100, 200, &ID3) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_remove(NULL, "a.txt", 0) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_remove(catalogue, NULL, 0) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_remove(catalogue, "", 0) == FILE_CATALOGUE_INVALID_ARGUMENT);

    assert(file_catalogue_remove(catalogue, "a.txt", 0) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_remove(catalogue, "a.txt", 0) == FILE_CATALOGUE_NOT_FOUND);

    assert(file_catalogue_get(catalogue, "a.txt", 0, &retrieved_ID) == FILE_CATALOGUE_NOT_FOUND);
    assert(file_catalogue_get_record(catalogue, ID1, &record) == FILE_CATALOGUE_NOT_FOUND);

    assert(catalogue->records->size == 3);
    assert(catalogue->free_IDs->size == 1);
    assert(catalogue->key_to_ID->size == 2);

    assert(file_catalogue_remove(catalogue, "c.txt", 1) == FILE_CATALOGUE_SUCCESS);

    // LIFO ID reuse
    assert(file_catalogue_insert(catalogue, "d.txt", 2, 500, 600, &ID4) == FILE_CATALOGUE_SUCCESS);
    assert(ID4 == ID3);

    assert(file_catalogue_insert(catalogue, "e.txt", 3, 700, 800, &ID5) == FILE_CATALOGUE_SUCCESS);
    assert(ID5 == ID1);

    assert(catalogue->records->size == 3);
    assert(catalogue->free_IDs->size == 0);
    assert(catalogue->key_to_ID->size == 3);

    assert(file_catalogue_get(catalogue, "b.txt", 0, &retrieved_ID) == FILE_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID2);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_update(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    uint32_t ID;
    FileRecord record;

    assert(file_catalogue_insert(catalogue, "data.txt", 3, 100, 200, &ID) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_update(catalogue, ID, 500, 600) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_get_record(catalogue, ID, &record) == FILE_CATALOGUE_SUCCESS);

    assert(record.size == 500);
    assert(record.last_modified == 600);
    assert(record.directory_id == 3);
    assert(strcmp(record.name, "data.txt") == 0);

    // Empty files and large file sizes
    assert(file_catalogue_update(catalogue, ID, 0, 0) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_update(catalogue, ID, UINT64_C(5368709120), 700) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_get_record(catalogue, ID, &record) == FILE_CATALOGUE_SUCCESS);
    assert(record.size == UINT64_C(5368709120));

    assert(file_catalogue_update(NULL, ID, 100, 200) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_update(catalogue, 100, 100, 200) == FILE_CATALOGUE_NOT_FOUND);

    assert(file_catalogue_remove(catalogue, "data.txt", 3) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_update(catalogue, ID, 100, 200) == FILE_CATALOGUE_NOT_FOUND);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_remove_files(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    uint32_t ID1, ID2, ID3, ID4, retrieved_ID;

    assert(file_catalogue_insert(catalogue, "a.txt", 1, 100, 200, &ID1) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_insert(catalogue, "b.txt", 1, 100, 200, &ID2) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_insert(catalogue, "a.txt", 2, 100, 200, &ID3) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_insert(catalogue, "c.txt", 1, 100, 200, &ID4) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_remove_files(NULL, 1) == FILE_CATALOGUE_INVALID_ARGUMENT);
    assert(file_catalogue_remove_files(catalogue, 1) == FILE_CATALOGUE_SUCCESS);

    assert(file_catalogue_get(catalogue, "a.txt", 1, &retrieved_ID) == FILE_CATALOGUE_NOT_FOUND);
    assert(file_catalogue_get(catalogue, "b.txt", 1, &retrieved_ID) == FILE_CATALOGUE_NOT_FOUND);
    assert(file_catalogue_get(catalogue, "c.txt", 1, &retrieved_ID) == FILE_CATALOGUE_NOT_FOUND);

    // Files in other directories remain unaffected
    assert(file_catalogue_get(catalogue, "a.txt", 2, &retrieved_ID) == FILE_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID3);

    assert(catalogue->records->size == 4);
    assert(catalogue->free_IDs->size == 3);
    assert(catalogue->key_to_ID->size == 1);

    assert(file_catalogue_remove_files(catalogue, 1) == FILE_CATALOGUE_SUCCESS);
    assert(file_catalogue_remove_files(catalogue, 100) == FILE_CATALOGUE_SUCCESS);
    assert(catalogue->free_IDs->size == 3);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_name_ownership(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 10) == FILE_CATALOGUE_SUCCESS);

    char name[] = "report.pdf";
    uint32_t ID, retrieved_ID;
    FileRecord record;

    assert(file_catalogue_insert(catalogue, name, 0, 100, 200, &ID) == FILE_CATALOGUE_SUCCESS);

    name[0] = 'X';

    assert(file_catalogue_get_record(catalogue, ID, &record) == FILE_CATALOGUE_SUCCESS);
    assert(strcmp(record.name, "report.pdf") == 0);

    assert(file_catalogue_get(catalogue, "report.pdf", 0, &retrieved_ID) == FILE_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID);

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


static void test_growth(void) {
    FileCatalogue *catalogue = NULL;
    assert(file_catalogue_create(&catalogue, 1) == FILE_CATALOGUE_SUCCESS);

    char name[64];
    uint32_t ID;
    FileRecord record;

    for (unsigned int i = 0; i < 1000; i++) {
        snprintf(name, sizeof(name), "file_%u.txt", i);

        assert(file_catalogue_insert(catalogue, name, i % 10, i, 200, &ID) == FILE_CATALOGUE_SUCCESS);
        assert(ID == i);
    }

    assert(catalogue->records->size == 1000);
    assert(catalogue->key_to_ID->size == 1000);

    for (unsigned int i = 0; i < 1000; i++) {
        snprintf(name, sizeof(name), "file_%u.txt", i);

        assert(file_catalogue_get(catalogue, name, i % 10, &ID) == FILE_CATALOGUE_SUCCESS);
        assert(ID == i);

        assert(file_catalogue_get_record(catalogue, ID, &record) == FILE_CATALOGUE_SUCCESS);
        assert(strcmp(record.name, name) == 0);
        assert(record.directory_id == i % 10);
        assert(record.size == i);
    }

    assert(file_catalogue_destroy(&catalogue) == FILE_CATALOGUE_SUCCESS);
}


int main(void) {
    test_create_destroy();
    test_insert();
    test_get();
    test_get_record();
    test_remove_and_reuse();
    test_update();
    test_remove_files();
    test_name_ownership();
    test_growth();

    printf("All file catalogue tests passed.\n");

    return 0;
}