#include "common/data_structures/dynamic_array.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

DynamicArrayStatus dynamic_array_create(DynamicArray **dynamic_array, size_t element_size, size_t capacity) {
    if(dynamic_array == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; 
    } // Invalid pointer to DynamicArray

    *dynamic_array = NULL;
    
    if (element_size == 0) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT;
    } // Invalid element size

    if (capacity == 0) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT;
    } // Invalid capacity

    if (capacity > SIZE_MAX / element_size) {
        return DYNAMIC_ARRAY_INTEGER_OVERFLOW;
    } // Check for integer overflow in memory allocation

    *dynamic_array = malloc(sizeof(DynamicArray));
    if (*dynamic_array == NULL) return  DYNAMIC_ARRAY_MEMORY_ALLOCATION_FAILED; // Memory allocation failed

    (*dynamic_array) -> data =  malloc(element_size * capacity);
    if ((*dynamic_array) -> data == NULL) {
        free(*dynamic_array); // Free the previously allocated memory
        *dynamic_array = NULL;
        return DYNAMIC_ARRAY_MEMORY_ALLOCATION_FAILED; // Memory allocation failed
    }

    (*dynamic_array)->element_size = element_size;
    (*dynamic_array)->size = 0;
    (*dynamic_array)->capacity = capacity;

    return DYNAMIC_ARRAY_SUCCESS;
}


DynamicArrayStatus dynamic_array_destroy(DynamicArray **dynamic_array) {
    if (dynamic_array == NULL || *dynamic_array == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray
    }
    free((*dynamic_array)->data);
    free(*dynamic_array);
    *dynamic_array = NULL;
    return DYNAMIC_ARRAY_SUCCESS;
}



DynamicArrayStatus dynamic_array_resize(DynamicArray *dynamic_array, size_t new_capacity) {
    if (dynamic_array == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray
    }

    if(new_capacity == 0 || new_capacity < dynamic_array->size) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; 
    } // Invalid new capacity

    if (new_capacity > SIZE_MAX / dynamic_array->element_size) {
        return DYNAMIC_ARRAY_INTEGER_OVERFLOW;
    } // Check for integer overflow in memory allocation

    void *new_data = realloc(dynamic_array->data, dynamic_array->element_size * new_capacity);
    if (new_data == NULL) {
        return DYNAMIC_ARRAY_MEMORY_ALLOCATION_FAILED; 
    } // Memory allocation failed

    dynamic_array->data = new_data;
    dynamic_array->capacity = new_capacity;
    return DYNAMIC_ARRAY_SUCCESS;
}


DynamicArrayStatus dynamic_array_append(DynamicArray *dynamic_array, const void *element) {
    if(dynamic_array == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray 
    }

    if(element == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to element
    }

    if(dynamic_array->size == dynamic_array->capacity) {
        if(dynamic_array->capacity > SIZE_MAX / 2) {
            return DYNAMIC_ARRAY_INTEGER_OVERFLOW; // Prevent integer overflow when doubling capacity
        }
        DynamicArrayStatus resize_status = dynamic_array_resize(dynamic_array, dynamic_array->capacity * 2);
        if(resize_status != DYNAMIC_ARRAY_SUCCESS) {
            return resize_status; // Failed to resize the array
        }
    }

    memcpy((unsigned char *)dynamic_array->data + dynamic_array->size * dynamic_array->element_size, element, dynamic_array->element_size);
    dynamic_array->size++;

    return DYNAMIC_ARRAY_SUCCESS;
}


DynamicArrayStatus dynamic_array_get(const DynamicArray *dynamic_array, size_t index, void *out_element) {
    if (dynamic_array == NULL || out_element == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray or output element
    }

    if (index >= dynamic_array->size) {
        return DYNAMIC_ARRAY_INDEX_OUT_OF_BOUNDS; // Index is out of bounds
    }

    memcpy(out_element, (unsigned char *)dynamic_array->data + index * dynamic_array->element_size, dynamic_array->element_size);
    return DYNAMIC_ARRAY_SUCCESS;
}


DynamicArrayStatus dynamic_array_set(DynamicArray *dynamic_array, size_t index, const void *element) {
    if (dynamic_array == NULL || element == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray or element
    }

    if (index >= dynamic_array->size) {
        return DYNAMIC_ARRAY_INDEX_OUT_OF_BOUNDS; // Index is out of bounds
    }

    memcpy((unsigned char *)dynamic_array->data + index * dynamic_array->element_size, element, dynamic_array->element_size);
    return DYNAMIC_ARRAY_SUCCESS;
}


DynamicArrayStatus dynamic_array_pop(DynamicArray *dynamic_array, void *out_element) {
    if (dynamic_array == NULL || out_element == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray
    }

    if (dynamic_array->size == 0) {
        return DYNAMIC_ARRAY_INDEX_OUT_OF_BOUNDS; // Array is empty, cannot pop
    }

    memcpy(out_element, (unsigned char *)dynamic_array->data + (dynamic_array->size - 1) * dynamic_array->element_size, dynamic_array->element_size);

    dynamic_array->size--;
    return DYNAMIC_ARRAY_SUCCESS;
}


DynamicArrayStatus dynamic_array_clear(DynamicArray *dynamic_array) {
    if (dynamic_array == NULL) {
        return DYNAMIC_ARRAY_INVALID_ARGUMENT; // Invalid pointer to DynamicArray
    }

    dynamic_array->size = 0;
    return DYNAMIC_ARRAY_SUCCESS;
}