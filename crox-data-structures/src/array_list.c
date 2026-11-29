#include "array_list.h"
#include "array_list_shared.h"
#include <stddef.h>
#include <stdint.h>

i32 array_list_get_length(array_list_t list)
{
    if (list == NULL)
        return 0;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->get_length(list);
}

size_t array_list_get_element_size(array_list_t list)
{
    if (list == NULL)
        return 0;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->get_element_size(list);
}

rc_t array_list_resize(array_list_t list, i32 length)
{
    if (list == NULL)
        return RC_NOT_INITIALIZED;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->resize(list, length);
}

rc_t array_list_clear(array_list_t list)
{
    if (list == NULL)
        return RC_NOT_INITIALIZED;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->clear(list);
}

rc_t array_list_copy(array_list_t *out, array_list_t source)
{
    return array_list_copy_from_view(out, array_list_as_view(source));
}

rc_t array_list_copy_from_view(array_list_t *out, array_list_view_t source)
{
    if (out == NULL)
        return RC_BAD_INPUT_ARG;
    *out = NULL;
    if (source.list == NULL)
        return RC_BAD_INPUT_ARG;
    const array_list_internal_hdr *internal = (const array_list_internal_hdr *)source.list;
    return internal->copy(out, source);
}

void array_list_free(array_list_t list)
{
    if (list == NULL)
        return;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    internal->free(list);
}

void *array_list_get_element(array_list_t list, i32 index)
{
    if (list == NULL)
        return NULL;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->get_element(list, index);
}

static rc_t array_list_get_internal(array_list_t list, i32 index, void *out, size_t size)
{
    if (list == NULL)
        return RC_NOT_INITIALIZED;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->get(list, index, out, size);
}

static rc_t array_list_set_internal(array_list_t list, i32 index, const void *v, size_t size)
{
    if (list == NULL)
        return RC_NOT_INITIALIZED;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->set(list, index, v, size);
}

static rc_t array_list_append_internal(array_list_t list, const void *v, size_t size)
{
    if (list == NULL)
        return RC_NOT_INITIALIZED;
    array_list_internal_hdr *internal = (array_list_internal_hdr *)list;
    return internal->append(list, v, size);
}

rc_t array_list_append(array_list_t list, const void *element)
{
    /* Size 0 lets the implementation substitute its own element size, since
     * the facade has no way to know it for an untyped append. */
    return array_list_append_internal(list, element, 0);
}

/* Emit the typed getter, setter and appender for one value type. Each getter
 * returns the value type's zero/false/NULL sentinel on failure; see
 * array_list.h for the full contract. */
#define DEFINE_ARRAY_LIST_ACCESSORS(suffix, type, zero)                          \
    type array_list_get_##suffix(array_list_##suffix##_t list, i32 index)        \
    {                                                                            \
        type v = zero;                                                           \
        array_list_get_internal(list, index, &v, sizeof(v));                     \
        return v;                                                                \
    }                                                                            \
    rc_t array_list_set_##suffix(array_list_##suffix##_t list, i32 index, type v) \
    {                                                                            \
        return array_list_set_internal(list, index, &v, sizeof(v));               \
    }                                                                            \
    rc_t array_list_append_##suffix(array_list_##suffix##_t list, type v)        \
    {                                                                            \
        return array_list_append_internal(list, &v, sizeof(v));                   \
    }

DEFINE_ARRAY_LIST_ACCESSORS(i8, i8, 0)
DEFINE_ARRAY_LIST_ACCESSORS(u8, u8, 0)
DEFINE_ARRAY_LIST_ACCESSORS(i16, i16, 0)
DEFINE_ARRAY_LIST_ACCESSORS(u16, u16, 0)
DEFINE_ARRAY_LIST_ACCESSORS(i32, i32, 0)
DEFINE_ARRAY_LIST_ACCESSORS(u32, u32, 0)
DEFINE_ARRAY_LIST_ACCESSORS(i64, i64, 0)
DEFINE_ARRAY_LIST_ACCESSORS(u64, u64, 0)
DEFINE_ARRAY_LIST_ACCESSORS(f32, f32, 0)
DEFINE_ARRAY_LIST_ACCESSORS(f64, f64, 0)
DEFINE_ARRAY_LIST_ACCESSORS(bool, bool, false)

/* The pointer variant is written out because its setter and appender take a
 * const void * and store the pointer value itself, not the bytes it points to. */
void *array_list_get_ptr(array_list_ptr_t list, i32 index)
{
    void *v = NULL;
    array_list_get_internal(list, index, &v, sizeof(v));
    return v;
}

rc_t array_list_set_ptr(array_list_ptr_t list, i32 index, const void *v)
{
    return array_list_set_internal(list, index, &v, sizeof(v));
}

rc_t array_list_append_ptr(array_list_ptr_t list, const void *v)
{
    return array_list_append_internal(list, &v, sizeof(v));
}
