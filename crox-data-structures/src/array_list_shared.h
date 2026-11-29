
#ifndef ARRAY_LIST_SHARED_H
#define ARRAY_LIST_SHARED_H

#include "array_list.h"
#include "crox_types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Internal vtable shared between the array list facade and its
 * implementations. Not part of the public API: callers use array_list.h,
 * array_list_view.h, greedy_array_list.h, or standard_array_list.h instead. */

/** @brief Read @p size bytes from element @p index into @p out. */
typedef rc_t (*array_list_api_get)(array_list_t list, i32 index, void *out, size_t size);

/** @brief Write @p size bytes from @p v into element @p index. */
typedef rc_t (*array_list_api_set)(array_list_t list, i32 index, const void *v, size_t size);

/** @brief Append an element and copy @p size bytes from @p v into it. A @p size of 0 copies a
 *         whole element; a NULL @p v appends a zeroed element. */
typedef rc_t (*array_list_api_append)(array_list_t list, const void *v, size_t size);

/** @brief Return a pointer to element @p index's raw bytes, or NULL if out of bounds. */
typedef void *(*array_list_api_get_element)(array_list_t list, i32 index);

/** @brief Return the element count. */
typedef i32 (*array_list_api_get_length)(array_list_t list);

/** @brief Return the size of one element in bytes. */
typedef size_t (*array_list_api_get_element_size)(array_list_t list);

/** @brief Change the element count to @p length, preserving existing elements. */
typedef rc_t (*array_list_api_resize)(array_list_t list, i32 length);

/** @brief Remove every element. */
typedef rc_t (*array_list_api_clear)(array_list_t list);

/** @brief Release the list and its backing store. */
typedef void (*array_list_api_free)(array_list_t list);

/** @brief Create a new list of the implementation's own kind holding a copy of @p source. */
typedef rc_t (*array_list_api_copy)(array_list_t *out, array_list_view_t source);

/**
 * @brief Function table placed at the start of every concrete array list so
 *        that the list handle can be dispatched without knowing its type.
 */
typedef struct
{
    array_list_api_get get;
    array_list_api_set set;
    array_list_api_append append;
    array_list_api_get_element get_element;
    array_list_api_get_length get_length;
    array_list_api_get_element_size get_element_size;
    array_list_api_resize resize;
    array_list_api_clear clear;
    array_list_api_free free;
    array_list_api_copy copy;
} array_list_internal_hdr;

/**
 * @brief Contiguous element storage shared by the concrete list implementations.
 *
 * Every implementation keeps fixed-size elements in a single byte buffer, so
 * element access, bounds checks, append, clear, and teardown are identical
 * across them. Only the resize policy differs, which each implementation
 * supplies through @c header.resize; append and clear are expressed in terms
 * of it. Each implementation also supplies @c header.copy, its own copy
 * constructor, so that copying a list yields one of the same kind. @c allocated_bytes records the current allocation size, which lets an
 * implementation reuse the buffer when it is large enough. @c data is NULL
 * whenever @c allocated_bytes is 0.
 */
typedef struct
{
    array_list_internal_hdr header;
    uint8_t *data;
    size_t allocated_bytes;
    i32 length;
    size_t type_size;
} array_list_storage;

/* True when a * b cannot be represented as a size_t. */
static inline bool array_list_mul_overflows(size_t a, size_t b)
{
    return b != 0 && a > SIZE_MAX / b;
}

/* Byte size of `length` elements of `type_size`, or false if it overflows. */
static inline bool array_list_bytes_for(i32 length, size_t type_size, size_t *out_bytes)
{
    if (array_list_mul_overflows((size_t)length, type_size))
        return false;
    *out_bytes = (size_t)length * type_size;
    return true;
}

/* True when a + b cannot be represented as a size_t. */
static inline bool array_list_add_overflows(size_t a, size_t b)
{
    return a > SIZE_MAX - b;
}

static inline bool array_list_storage_in_bounds(const array_list_storage *storage, i32 index)
{
    return index >= 0 && index < storage->length;
}

static inline uint8_t *array_list_storage_element_unchecked(array_list_storage *storage, i32 index)
{
    return storage->data + (size_t)index * storage->type_size;
}

/* Copy `size` bytes from element `index` into `out`. */
static inline rc_t array_list_storage_get(array_list_t list, i32 index, void *out, size_t size)
{
    array_list_storage *storage = (array_list_storage *)list;
    if (!array_list_storage_in_bounds(storage, index) || size > storage->type_size)
        return RC_BAD_INPUT_ARG;

    memcpy(out, array_list_storage_element_unchecked(storage, index), size);
    return RC_OK;
}

/* Copy `size` bytes from `v` into element `index`. */
static inline rc_t array_list_storage_set(array_list_t list, i32 index, const void *v, size_t size)
{
    array_list_storage *storage = (array_list_storage *)list;
    if (!array_list_storage_in_bounds(storage, index) || size > storage->type_size)
        return RC_BAD_INPUT_ARG;

    memcpy(array_list_storage_element_unchecked(storage, index), v, size);
    return RC_OK;
}

/* Grow by one zeroed element through the implementation's resize policy, then
 * copy `size` bytes of `v` into it (a whole element when `size` is 0). */
static inline rc_t array_list_storage_append(array_list_t list, const void *v, size_t size)
{
    array_list_storage *storage = (array_list_storage *)list;
    if (size > storage->type_size)
        return RC_BAD_INPUT_ARG;
    if (storage->length == INT32_MAX)
        return RC_NOT_ALLOWED;

    i32 index = storage->length;
    rc_t rc = storage->header.resize(list, index + 1);
    if (rc != RC_OK)
        return rc;

    if (v != NULL)
        memcpy(array_list_storage_element_unchecked(storage, index), v, size == 0 ? storage->type_size : size);
    return RC_OK;
}

/* Return a pointer to element `index`'s raw bytes, or NULL if out of bounds. */
static inline void *array_list_storage_get_element(array_list_t list, i32 index)
{
    array_list_storage *storage = (array_list_storage *)list;
    if (!array_list_storage_in_bounds(storage, index))
        return NULL;
    return array_list_storage_element_unchecked(storage, index);
}

static inline i32 array_list_storage_get_length(array_list_t list)
{
    return ((array_list_storage *)list)->length;
}

static inline size_t array_list_storage_get_element_size(array_list_t list)
{
    return ((array_list_storage *)list)->type_size;
}

static inline rc_t array_list_storage_clear(array_list_t list)
{
    array_list_storage *storage = (array_list_storage *)list;
    return storage->header.resize(list, 0);
}

/* Release a list's backing store and handle. */
static inline void array_list_storage_free(array_list_t list)
{
    array_list_storage *storage = (array_list_storage *)list;
    free(storage->data);
    free(storage);
}

/*
 * Allocate and initialise a list: validate the arguments, allocate a zeroed
 * store sized exactly to `length` elements (none when `length` is 0), wire the
 * shared accessors into the vtable, and install `resize` and `copy` as the
 * implementation's resize policy and copy constructor.
 */
static inline rc_t array_list_storage_init(array_list_t *out,             //
                                           i32 length,                    //
                                           size_t type_size,              //
                                           array_list_api_resize resize,  //
                                           array_list_api_copy copy)
{
    if (out == NULL)
        return RC_BAD_INPUT_ARG;
    *out = NULL;

    if (length < 0 || type_size == 0)
        return RC_BAD_INPUT_ARG;

    size_t total_bytes = 0;
    if (!array_list_bytes_for(length, type_size, &total_bytes))
        return RC_BAD_INPUT_ARG;

    array_list_storage *storage = (array_list_storage *)calloc(1, sizeof(array_list_storage));
    if (storage == NULL)
        return RC_MEM_ALLOC_ERROR;

    if (total_bytes > 0)
    {
        storage->data = (uint8_t *)calloc(1, total_bytes);
        if (storage->data == NULL)
        {
            free(storage);
            return RC_MEM_ALLOC_ERROR;
        }
    }

    storage->length = length;
    storage->type_size = type_size;
    storage->allocated_bytes = total_bytes;

    storage->header.get = array_list_storage_get;
    storage->header.set = array_list_storage_set;
    storage->header.append = array_list_storage_append;
    storage->header.get_element = array_list_storage_get_element;
    storage->header.get_length = array_list_storage_get_length;
    storage->header.get_element_size = array_list_storage_get_element_size;
    storage->header.resize = resize;
    storage->header.clear = array_list_storage_clear;
    storage->header.free = array_list_storage_free;
    storage->header.copy = copy;

    *out = storage;
    return RC_OK;
}

/*
 * Allocate a list with `source`'s length and element size, installing
 * `resize` and `copy` as its resize policy and copy constructor, and copy every
 * element across. Elements are
 * copied one at a time through the view so the source may be any list
 * implementation, not only one backed by array_list_storage.
 */
static inline rc_t array_list_storage_init_copy(array_list_t *out,             //
                                                array_list_view_t source,      //
                                                array_list_api_resize resize,  //
                                                array_list_api_copy copy)
{
    if (out == NULL)
        return RC_BAD_INPUT_ARG;
    *out = NULL;

    if (source.list == NULL)
        return RC_BAD_INPUT_ARG;

    i32 length = array_list_view_get_length(source);
    size_t type_size = array_list_view_get_element_size(source);

    array_list_t list = NULL;
    rc_t rc = array_list_storage_init(&list, length, type_size, resize, copy);
    if (rc != RC_OK)
        return rc;

    array_list_storage *storage = (array_list_storage *)list;
    for (i32 index = 0; index < length; index++)
        memcpy(array_list_storage_element_unchecked(storage, index), array_list_view_get_element(source, index), type_size);

    *out = list;
    return RC_OK;
}

#endif // ARRAY_LIST_SHARED_H
