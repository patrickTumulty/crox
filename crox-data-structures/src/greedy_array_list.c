#include "greedy_array_list.h"
#include "array_list_shared.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Capacity to grow to when `required_bytes` no longer fits: at least double
 * the current allocation, falling back to the exact requirement when doubling
 * would overflow. */
static size_t greedy_array_list_grown_capacity(size_t allocated_bytes, size_t required_bytes)
{
    if (array_list_add_overflows(allocated_bytes, allocated_bytes))
        return required_bytes;
    size_t doubled = allocated_bytes * 2;
    return doubled > required_bytes ? doubled : required_bytes;
}

/* Greedy resize: keep the existing allocation and only grow it when the new
 * length exceeds the current capacity. */
static rc_t greedy_array_list_resize(array_list_t list, i32 length)
{
    array_list_storage *storage = (array_list_storage *)list;
    if (length < 0)
        return RC_BAD_INPUT_ARG;

    size_t required_bytes = 0;
    if (!array_list_bytes_for(length, storage->type_size, &required_bytes))
        return RC_BAD_INPUT_ARG;
    size_t used_bytes = (size_t)storage->length * storage->type_size;

    if (storage->allocated_bytes < required_bytes)
    {
        size_t capacity = greedy_array_list_grown_capacity(storage->allocated_bytes, required_bytes);
        /* Allocate before freeing so a failed allocation leaves the list
         * untouched rather than pointing at freed memory. */
        uint8_t *new_data = (uint8_t *)calloc(1, capacity);
        if (new_data == NULL)
            return RC_MEM_ALLOC_ERROR;
        if (used_bytes > 0)
            memcpy(new_data, storage->data, used_bytes);
        free(storage->data);
        storage->data = new_data;
        storage->allocated_bytes = capacity;
    }
    else if (required_bytes < used_bytes)
    {
        /* The dropped tail stays in the retained allocation; zero it so that
         * growing back into it yields zeroed elements, as the contract says. */
        memset(storage->data + required_bytes, 0, used_bytes - required_bytes);
    }

    storage->length = length;
    return RC_OK;
}

rc_t array_list_init_greedy(array_list_t *out, i32 length, size_t typeSize)
{
    return array_list_storage_init(out, length, typeSize, greedy_array_list_resize, array_list_init_greedy_copy);
}

rc_t array_list_init_greedy_copy(array_list_t *out, array_list_view_t source)
{
    return array_list_storage_init_copy(out, source, greedy_array_list_resize, array_list_init_greedy_copy);
}

/* Emit a typed wrapper that creates a greedy list whose elements are one
 * `type`, forwarding to array_list_init_greedy() with sizeof(type). */
#define DEFINE_GREEDY_ARRAY_LIST_INIT(suffix, type)                     \
    rc_t array_list_init_greedy_##suffix(array_list_t *out, i32 length) \
    {                                                                   \
        return array_list_init_greedy(out, length, sizeof(type));       \
    }

DEFINE_GREEDY_ARRAY_LIST_INIT(i8, int8_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(u8, uint8_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(i16, int16_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(u16, uint16_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(i32, int32_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(u32, uint32_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(i64, int64_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(u64, uint64_t)
DEFINE_GREEDY_ARRAY_LIST_INIT(f32, float)
DEFINE_GREEDY_ARRAY_LIST_INIT(f64, double)
DEFINE_GREEDY_ARRAY_LIST_INIT(bool, bool)
DEFINE_GREEDY_ARRAY_LIST_INIT(ptr, void *)
