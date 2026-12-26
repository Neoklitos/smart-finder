#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "common/metadata/directory_catalogue.h"


static void test_create_destroy(void) {
    DirectoryCatalogue *catalogue = NULL;

    assert(directory_catalogue_create(NULL, 10) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_create(&catalogue, 0) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_create(&catalogue, SIZE_MAX) == DIRECTORY_CATALOGUE_INTEGER_OVERFLOW);

    assert(directory_catalogue_create(&catalogue, 10) == DIRECTORY_CATALOGUE_SUCCESS);

    assert(catalogue != NULL);
    assert(catalogue->records->size == 0);
    assert(catalogue->path_to_ID->size == 0);
    assert(catalogue->free_IDs->size == 0);

    assert(directory_catalogue_destroy(NULL) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(catalogue == NULL);
    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
}


static void test_insert(void) {
    DirectoryCatalogue *catalogue = NULL;
    assert(directory_catalogue_create(&catalogue, 2) == DIRECTORY_CATALOGUE_SUCCESS);

    uint32_t ID1, ID2, duplicate_ID;

    assert(directory_catalogue_insert(NULL, "C:\\Documents", &ID1) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_insert(catalogue, NULL, &ID1) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_insert(catalogue, "", &ID1) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_insert(catalogue, "C:\\Documents", NULL) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);

    assert(directory_catalogue_insert(catalogue, "C:\\Documents", &ID1) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(directory_catalogue_insert(catalogue, "C:\\Downloads", &ID2) == DIRECTORY_CATALOGUE_SUCCESS);

    assert(ID1 == 0);
    assert(ID2 == 1);

    assert(directory_catalogue_insert(catalogue, "C:\\Documents", &duplicate_ID) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(duplicate_ID == ID1);

    assert(catalogue->records->size == 2);
    assert(catalogue->path_to_ID->size == 2);

    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
}


static void test_get(void) {
    DirectoryCatalogue *catalogue = NULL;
    assert(directory_catalogue_create(&catalogue, 10) == DIRECTORY_CATALOGUE_SUCCESS);

    uint32_t ID, retrieved_ID;

    assert(directory_catalogue_insert(catalogue, "C:\\Documents", &ID) == DIRECTORY_CATALOGUE_SUCCESS);

    assert(directory_catalogue_get(catalogue, "C:\\Documents", &retrieved_ID) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID);

    assert(directory_catalogue_get(catalogue, "C:\\Unknown", &retrieved_ID) == DIRECTORY_CATALOGUE_NOT_FOUND);

    assert(directory_catalogue_get(NULL, "C:\\Documents", &retrieved_ID) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_get(catalogue, NULL, &retrieved_ID) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_get(catalogue, "", &retrieved_ID) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_get(catalogue, "C:\\Documents", NULL) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);

    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
}


static void test_get_path(void) {
    DirectoryCatalogue *catalogue = NULL;
    assert(directory_catalogue_create(&catalogue, 10) == DIRECTORY_CATALOGUE_SUCCESS);

    uint32_t ID;
    const char *path = NULL;

    assert(directory_catalogue_insert(catalogue, "C:\\Documents", &ID) == DIRECTORY_CATALOGUE_SUCCESS);

    assert(directory_catalogue_get_path(catalogue, ID, &path) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(strcmp(path, "C:\\Documents") == 0);

    assert(directory_catalogue_get_path(catalogue, 100, &path) == DIRECTORY_CATALOGUE_NOT_FOUND);

    assert(directory_catalogue_get_path(NULL, ID, &path) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_get_path(catalogue, ID, NULL) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);

    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
}


static void test_remove_and_reuse(void) {
    DirectoryCatalogue *catalogue = NULL;
    assert(directory_catalogue_create(&catalogue, 10) == DIRECTORY_CATALOGUE_SUCCESS);

    uint32_t ID1, ID2, ID3, ID4, ID5, retrieved_ID;
    const char *path = NULL;

    assert(directory_catalogue_insert(catalogue, "C:\\Documents", &ID1) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(directory_catalogue_insert(catalogue, "C:\\Downloads", &ID2) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(directory_catalogue_insert(catalogue, "C:\\Pictures", &ID3) == DIRECTORY_CATALOGUE_SUCCESS);

    assert(directory_catalogue_remove(NULL, "C:\\Documents") == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_remove(catalogue, NULL) == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);
    assert(directory_catalogue_remove(catalogue, "") == DIRECTORY_CATALOGUE_INVALID_ARGUMENT);

    assert(directory_catalogue_remove(catalogue, "C:\\Documents") == DIRECTORY_CATALOGUE_SUCCESS);
    assert(directory_catalogue_remove(catalogue, "C:\\Documents") == DIRECTORY_CATALOGUE_NOT_FOUND);

    assert(directory_catalogue_get(catalogue, "C:\\Documents", &retrieved_ID) == DIRECTORY_CATALOGUE_NOT_FOUND);
    assert(directory_catalogue_get_path(catalogue, ID1, &path) == DIRECTORY_CATALOGUE_NOT_FOUND);

    assert(catalogue->records->size == 3);
    assert(catalogue->free_IDs->size == 1);
    assert(catalogue->path_to_ID->size == 2);

    assert(directory_catalogue_remove(catalogue, "C:\\Pictures") == DIRECTORY_CATALOGUE_SUCCESS);

    // Check LIFO ID reuse
    assert(directory_catalogue_insert(catalogue, "C:\\Music", &ID4) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(ID4 == ID3);

    assert(directory_catalogue_insert(catalogue, "C:\\Videos", &ID5) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(ID5 == ID1);

    assert(catalogue->records->size == 3);
    assert(catalogue->free_IDs->size == 0);
    assert(catalogue->path_to_ID->size == 3);

    // Verify that the unaffected directory retains its ID
    assert(directory_catalogue_get(catalogue, "C:\\Downloads", &retrieved_ID) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID2);

    assert(directory_catalogue_get_path(catalogue, ID4, &path) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(strcmp(path, "C:\\Music") == 0);

    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
}


static void test_path_ownership(void) {
    DirectoryCatalogue *catalogue = NULL;
    assert(directory_catalogue_create(&catalogue, 10) == DIRECTORY_CATALOGUE_SUCCESS);

    char original_path[] = "C:\\Documents";
    uint32_t ID, retrieved_ID;
    const char *stored_path = NULL;

    assert(directory_catalogue_insert(catalogue, original_path, &ID) == DIRECTORY_CATALOGUE_SUCCESS);

    // Modify the original string
    original_path[3] = 'X';

    assert(directory_catalogue_get_path(catalogue, ID, &stored_path) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(strcmp(stored_path, "C:\\Documents") == 0);

    assert(directory_catalogue_get(catalogue, "C:\\Documents", &retrieved_ID) == DIRECTORY_CATALOGUE_SUCCESS);
    assert(retrieved_ID == ID);

    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
}


static void test_growth(void) {
    DirectoryCatalogue *catalogue = NULL;
    assert(directory_catalogue_create(&catalogue, 1) == DIRECTORY_CATALOGUE_SUCCESS);

    char path[64];
    uint32_t ID;

    for (unsigned int i = 0; i < 1000; i++) {
        snprintf(path, sizeof(path), "C:\\Directories\\Directory_%u", i);

        assert(directory_catalogue_insert(catalogue, path, &ID) == DIRECTORY_CATALOGUE_SUCCESS);
        assert(ID == i);
    }

    assert(catalogue->records->size == 1000);
    assert(catalogue->path_to_ID->size == 1000);

    for (unsigned int i = 0; i < 1000; i++) {
        snprintf(path, sizeof(path), "C:\\Directories\\Directory_%u", i);

        const char *stored_path = NULL;

        assert(directory_catalogue_get(catalogue, path, &ID) == DIRECTORY_CATALOGUE_SUCCESS);
        assert(ID == i);

        assert(directory_catalogue_get_path(catalogue, ID, &stored_path) == DIRECTORY_CATALOGUE_SUCCESS);
        assert(strcmp(stored_path, path) == 0);
    }

    assert(directory_catalogue_destroy(&catalogue) == DIRECTORY_CATALOGUE_SUCCESS);
}


int main(void) {
    test_create_destroy();
    test_insert();
    test_get();
    test_get_path();
    test_remove_and_reuse();
    test_path_ownership();
    test_growth();

    printf("All directory catalogue tests passed.\n");

    return 0;
}