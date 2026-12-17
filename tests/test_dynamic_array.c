#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "common/data_structures/dynamic_array.h"

void dynamic_array_create_test(void) {
    DynamicArray *arr = NULL;

    // Invalid arguments
    assert(dynamic_array_create(NULL, sizeof(int), 10) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, 0, 10) == INVALID_ARGUMENT);
    assert(arr == NULL);

    assert(dynamic_array_create(&arr, sizeof(int), 0) == INVALID_ARGUMENT);
    assert(arr == NULL);

    // Integer overflow
    assert(dynamic_array_create(&arr, 2, SIZE_MAX) == INTEGER_OVERFLOW);
    assert(arr == NULL);

    // Successful creation
    assert(dynamic_array_create(&arr, sizeof(int), 10) == SUCCESS);
    assert(arr != NULL);
    assert(arr->data != NULL);
    assert(arr->element_size == sizeof(int));
    assert(arr->size == 0);
    assert(arr->capacity == 10);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
    assert(arr == NULL);

    // Different data type and minimum capacity
    assert(dynamic_array_create(&arr, sizeof(double), 1) == SUCCESS);
    assert(arr != NULL);
    assert(arr->data != NULL);
    assert(arr->element_size == sizeof(double));
    assert(arr->size == 0);
    assert(arr->capacity == 1);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_destroy_test(void) {
    DynamicArray *arr = NULL;

    assert(dynamic_array_destroy(NULL) == INVALID_ARGUMENT);
    assert(dynamic_array_destroy(&arr) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 10) == SUCCESS);
    assert(dynamic_array_destroy(&arr) == SUCCESS);
    assert(arr == NULL);

    // Attempt to destroy again
    assert(dynamic_array_destroy(&arr) == INVALID_ARGUMENT);
}


void dynamic_array_resize_test(void) {
    DynamicArray *arr = NULL;

    assert(dynamic_array_resize(NULL, 10) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 5) == SUCCESS);

    int a = 10;
    int b = 20;
    int result;

    assert(dynamic_array_append(arr, &a) == SUCCESS);
    assert(dynamic_array_append(arr, &b) == SUCCESS);

    // Expand
    assert(dynamic_array_resize(arr, 20) == SUCCESS);
    assert(arr->capacity == 20);
    assert(arr->size == 2);

    // Check preserved elements
    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 10);

    assert(dynamic_array_get(arr, 1, &result) == SUCCESS);
    assert(result == 20);

    // Shrink
    assert(dynamic_array_resize(arr, 2) == SUCCESS);
    assert(arr->capacity == 2);
    assert(arr->size == 2);

    // Resize to the same capacity
    assert(dynamic_array_resize(arr, 2) == SUCCESS);

    // Invalid capacity and overflow
    assert(dynamic_array_resize(arr, 0) == INVALID_ARGUMENT);
    assert(dynamic_array_resize(arr, 1) == INVALID_ARGUMENT);
    assert(dynamic_array_resize(arr, SIZE_MAX) == INTEGER_OVERFLOW);

    // Failed operations must preserve the array
    assert(arr->capacity == 2);
    assert(arr->size == 2);

    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 10);

    assert(dynamic_array_get(arr, 1, &result) == SUCCESS);
    assert(result == 20);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_append_test(void) {
    DynamicArray *arr = NULL;
    int value = 10;
    int result;

    assert(dynamic_array_append(NULL, &value) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 2) == SUCCESS);

    assert(dynamic_array_append(arr, NULL) == INVALID_ARGUMENT);
    assert(arr->size == 0);

    // Append without resizing
    assert(dynamic_array_append(arr, &value) == SUCCESS);
    assert(arr->size == 1);
    assert(arr->capacity == 2);

    value = 20;
    assert(dynamic_array_append(arr, &value) == SUCCESS);
    assert(arr->size == 2);
    assert(arr->capacity == 2);

    // Automatic resizing
    value = 30;
    assert(dynamic_array_append(arr, &value) == SUCCESS);
    assert(arr->size == 3);
    assert(arr->capacity == 4);

    // Check stored values
    for (size_t i = 0; i < 3; i++) {
        assert(dynamic_array_get(arr, i, &result) == SUCCESS);
        assert(result == (int)(i + 1) * 10);
    }

    assert(dynamic_array_destroy(&arr) == SUCCESS);

    // Multiple automatic resizes
    assert(dynamic_array_create(&arr, sizeof(int), 1) == SUCCESS);

    for (int i = 0; i < 1000; i++) {
        assert(dynamic_array_append(arr, &i) == SUCCESS);
    }

    assert(arr->size == 1000);
    assert(arr->capacity == 1024);

    for (int i = 0; i < 1000; i++) {
        assert(dynamic_array_get(arr, (size_t)i, &result) == SUCCESS);
        assert(result == i);
    }

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_get_test(void) {
    DynamicArray *arr = NULL;
    int result;
    int value = 50;

    assert(dynamic_array_get(NULL, 0, &result) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 10) == SUCCESS);

    // Empty array
    assert(dynamic_array_get(arr, 0, &result) == INDEX_OUT_OF_BOUNDS);

    assert(dynamic_array_append(arr, &value) == SUCCESS);

    // Valid retrieval
    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 50);

    // Invalid arguments and indices
    assert(dynamic_array_get(arr, 0, NULL) == INVALID_ARGUMENT);
    assert(dynamic_array_get(arr, 1, &result) == INDEX_OUT_OF_BOUNDS);
    assert(dynamic_array_get(arr, SIZE_MAX, &result) == INDEX_OUT_OF_BOUNDS);

    assert(arr->size == 1);
    assert(arr->capacity == 10);

    // Retrieved value is a copy
    result = 100;

    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 50);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_set_test(void) {
    DynamicArray *arr = NULL;
    int value = 10;
    int result;

    assert(dynamic_array_set(NULL, 0, &value) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 5) == SUCCESS);

    assert(dynamic_array_set(arr, 0, &value) == INDEX_OUT_OF_BOUNDS);

    for (int i = 1; i <= 3; i++) {
        value = i * 10;
        assert(dynamic_array_append(arr, &value) == SUCCESS);
    }

    // Replace middle element
    value = 100;
    assert(dynamic_array_set(arr, 1, &value) == SUCCESS);

    assert(dynamic_array_get(arr, 1, &result) == SUCCESS);
    assert(result == 100);

    // Other elements remain unchanged
    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 10);

    assert(dynamic_array_get(arr, 2, &result) == SUCCESS);
    assert(result == 30);

    // Invalid arguments and indices
    assert(dynamic_array_set(arr, 0, NULL) == INVALID_ARGUMENT);
    assert(dynamic_array_set(arr, 3, &value) == INDEX_OUT_OF_BOUNDS);
    assert(dynamic_array_set(arr, SIZE_MAX, &value) == INDEX_OUT_OF_BOUNDS);

    assert(arr->size == 3);
    assert(arr->capacity == 5);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_pop_test(void) {
    DynamicArray *arr = NULL;
    int result;

    assert(dynamic_array_pop(NULL, &result) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 5) == SUCCESS);

    // Empty array
    assert(dynamic_array_pop(arr, &result) == INDEX_OUT_OF_BOUNDS);

    for (int i = 1; i <= 3; i++) {
        assert(dynamic_array_append(arr, &i) == SUCCESS);
    }

    assert(dynamic_array_pop(arr, NULL) == INVALID_ARGUMENT);
    assert(arr->size == 3);

    // Verify LIFO order
    for (int i = 3; i >= 1; i--) {
        assert(dynamic_array_pop(arr, &result) == SUCCESS);
        assert(result == i);
        assert(arr->size == (size_t)(i - 1));
        assert(arr->capacity == 5);
    }

    assert(arr->size == 0);
    assert(dynamic_array_pop(arr, &result) == INDEX_OUT_OF_BOUNDS);

    // Reuse after popping all elements
    int value = 100;
    assert(dynamic_array_append(arr, &value) == SUCCESS);
    assert(dynamic_array_pop(arr, &result) == SUCCESS);
    assert(result == 100);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_clear_test(void) {
    DynamicArray *arr = NULL;
    int result;

    assert(dynamic_array_clear(NULL) == INVALID_ARGUMENT);

    assert(dynamic_array_create(&arr, sizeof(int), 5) == SUCCESS);

    for (int i = 0; i < 5; i++) {
        assert(dynamic_array_append(arr, &i) == SUCCESS);
    }

    void *old_data = arr->data;

    // Clear while preserving allocated memory
    assert(dynamic_array_clear(arr) == SUCCESS);

    assert(arr->size == 0);
    assert(arr->capacity == 5);
    assert(arr->element_size == sizeof(int));
    assert(arr->data == old_data);

    assert(dynamic_array_get(arr, 0, &result) == INDEX_OUT_OF_BOUNDS);
    assert(dynamic_array_pop(arr, &result) == INDEX_OUT_OF_BOUNDS);

    // Clear an already empty array
    assert(dynamic_array_clear(arr) == SUCCESS);

    // Reuse after clearing
    int value = 100;
    assert(dynamic_array_append(arr, &value) == SUCCESS);
    assert(arr->size == 1);
    assert(arr->capacity == 5);

    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 100);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


void dynamic_array_generic_test(void) {
    DynamicArray *arr = NULL;

    // Double values
    double number = 3.125;
    double result;

    assert(dynamic_array_create(&arr, sizeof(double), 1) == SUCCESS);
    assert(dynamic_array_append(arr, &number) == SUCCESS);
    assert(dynamic_array_get(arr, 0, &result) == SUCCESS);
    assert(result == 3.125);

    assert(dynamic_array_destroy(&arr) == SUCCESS);

    // Character values
    char character = 'A';
    char char_result;

    assert(dynamic_array_create(&arr, sizeof(char), 1) == SUCCESS);
    assert(dynamic_array_append(arr, &character) == SUCCESS);
    assert(dynamic_array_get(arr, 0, &char_result) == SUCCESS);
    assert(char_result == 'A');

    assert(dynamic_array_destroy(&arr) == SUCCESS);

    // Custom structure
    typedef struct {
        int id;
        double score;
    } Record;

    Record record = {42, 9.5};
    Record record_result;

    assert(dynamic_array_create(&arr, sizeof(Record), 1) == SUCCESS);
    assert(dynamic_array_append(arr, &record) == SUCCESS);
    assert(dynamic_array_get(arr, 0, &record_result) == SUCCESS);
    assert(record_result.id == 42);
    assert(record_result.score == 9.5);

    assert(dynamic_array_destroy(&arr) == SUCCESS);
}


int main(void) {
    dynamic_array_create_test();
    dynamic_array_destroy_test();
    dynamic_array_resize_test();
    dynamic_array_append_test();
    dynamic_array_get_test();
    dynamic_array_set_test();
    dynamic_array_pop_test();
    dynamic_array_clear_test();
    dynamic_array_generic_test();

    printf("All dynamic array tests passed.\n");

    return 0;
}