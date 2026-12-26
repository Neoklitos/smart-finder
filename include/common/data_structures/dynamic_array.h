/*
 * Generic dynamic array with fixed-size elements and automatic capacity doubling.
 *
 * Elements are copied by value (shallow copy).
 * The caller is responsible for providing the correct element type,
 * valid buffers and managing any memory referenced by stored pointers.
 *
 * Append requires a source outside the array's allocated memory.
 * Source and destination buffers must not overlap.
 * Resizing may invalidate pointers to stored elements.
 *
 * Pop and clear retain the allocated capacity.
 * Destroy releases the allocated memory and resets the caller's pointer.
 * Create must not receive an output pointer that already owns an array.
 */

#ifndef SMARTFINDER_DYNAMIC_ARRAY_H
#define SMARTFINDER_DYNAMIC_ARRAY_H

#include <stddef.h>

typedef enum {
    DYNAMIC_ARRAY_SUCCESS,
    DYNAMIC_ARRAY_INVALID_ARGUMENT,
    DYNAMIC_ARRAY_MEMORY_ALLOCATION_FAILED,
    DYNAMIC_ARRAY_INTEGER_OVERFLOW,
    DYNAMIC_ARRAY_INDEX_OUT_OF_BOUNDS
} DynamicArrayStatus;


typedef struct {
    void *data;         // Pointer to the array data
    size_t element_size;        // Size of each element in the array
    size_t size;        // Current number of elements in the array
    size_t capacity;        // Maximum number of elements the array can hold
} DynamicArray;

DynamicArrayStatus dynamic_array_create(DynamicArray **dynamic_array, size_t element_size, size_t capacity);
DynamicArrayStatus dynamic_array_destroy(DynamicArray **dynamic_array);
DynamicArrayStatus dynamic_array_resize(DynamicArray *dynamic_array, size_t new_capacity);
DynamicArrayStatus dynamic_array_append(DynamicArray *dynamic_array, const void *element);
DynamicArrayStatus dynamic_array_get(const DynamicArray *dynamic_array, size_t index, void *out_element);
DynamicArrayStatus dynamic_array_set(DynamicArray *dynamic_array, size_t index, const void *element);
DynamicArrayStatus dynamic_array_pop(DynamicArray *dynamic_array, void *out_element);
DynamicArrayStatus dynamic_array_clear(DynamicArray *dynamic_array);
#endif