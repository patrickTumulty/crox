#include "standard_array_list.h"
#include "array_list_shared.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Standard resize: allocate a fresh, zeroed store sized exactly to the new
 * length, carry the surviving elements across, and release the old store, so
 * no spare capacity is ever retained. */
static rc_t standard_array_list_resize(array_list_t list, i32 length)
{
    array_list_storage *storage = (array_list_storage *)list;
    if (length < 0)
        return RC_BAD_INPUT_ARG;

    size_t required_bytes = 0;
    if (!array_list_bytes_for(length, storage->type_size, &required_bytes))
        return RC_BAD_INPUT_ARG;

    uint8_t *new_data = NULL;
    if (required_bytes > 0)
    {
        /* Allocate before freeing so a failed allocation leaves the list
         * untouched rather than pointing at freed memory. */
        new_data = (uint8_t *)calloc(1, required_bytes);
        if (new_data == NULL)
            return RC_MEM_ALLOC_ERROR;

        size_t kept_bytes = storage->allocated_bytes < required_bytes ? storage->allocated_bytes : required_bytes;
        if (kept_bytes > 0)
            memcpy(new_data, storage->data, kept_bytes);
    }

    free(storage->data);
    storage->data = new_data;
    storage->allocated_bytes = required_bytes;
    storage->length = length;
    return RC_OK;
}

rc_t array_list_init(array_list_t *out, i32 length, size_t typeSize)
{
    return array_list_storage_init(out, length, typeSize, standard_array_list_resize, array_list_init_copy);
}

rc_t array_list_init_copy(array_list_t *out, array_list_view_t source)
{
    return array_list_storage_init_copy(out, source, standard_array_list_resize, array_list_init_copy);
}

/* Emit a typed wrapper that creates a standard list whose elements are one
 * `type`, forwarding to array_list_init() with sizeof(type). */
#define DEFINE_STANDARD_ARRAY_LIST_INIT(suffix, type)            \
    rc_t array_list_init_##suffix(array_list_t *out, i32 length) \
    {                                                            \
        return array_list_init(out, length, sizeof(type));       \
    }

DEFINE_STANDARD_ARRAY_LIST_INIT(i8, int8_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(u8, uint8_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(i16, int16_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(u16, uint16_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(i32, int32_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(u32, uint32_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(i64, int64_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(u64, uint64_t)
DEFINE_STANDARD_ARRAY_LIST_INIT(f32, float)
DEFINE_STANDARD_ARRAY_LIST_INIT(f64, double)
DEFINE_STANDARD_ARRAY_LIST_INIT(bool, bool)
DEFINE_STANDARD_ARRAY_LIST_INIT(ptr, void *)
