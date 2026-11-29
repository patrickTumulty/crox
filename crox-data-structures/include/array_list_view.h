
#ifndef ARRAY_LIST_VIEW_H
#define ARRAY_LIST_VIEW_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "crox_types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Read-only view of an array list.
 *
 * Obtained from array_list_as_view() in array_list.h. A view exposes only
 * queries: there is no way to resize, append to, clear, free, or write through
 * it, so a function can return or accept one to hand out a list without giving
 * up control of it. Code that only reads lists needs to include just this
 * header.
 *
 * A view is a small value passed by copy. It is a struct rather than a bare
 * pointer so the compiler rejects passing it to a mutating array_list_*()
 * function. It shares the underlying list's storage: it always reflects the
 * list's current contents, and must not be used after the list is freed.
 * A pointer from array_list_view_get_element() is invalidated by any change to
 * the list's length, exactly as with array_list_get_element().
 *
 * Treat @c list as private; it exists only so the view can be passed by value.
 */
typedef struct
{
    const void *list;
} array_list_view_t;

/**
 * @brief Get the number of elements visible through a view.
 *
 * @param[in] view List view.
 * @return Element count, or 0 for a view of a NULL list.
 */
i32 array_list_view_get_length(array_list_view_t view);

/**
 * @brief Get the size of one element in bytes.
 *
 * @param[in] view List view.
 * @return Element size the list was created with, or 0 for a view of a NULL
 *         list.
 */
size_t array_list_view_get_element_size(array_list_view_t view);

/**
 * @brief Get a read-only pointer to an element's raw bytes.
 *
 * Cast it to a pointer to const of the element type the list was created with.
 *
 * @param[in] view  List view.
 * @param[in] index Element index.
 * @return Pointer to the element's bytes, or NULL for a view of a NULL list or
 *         an out-of-bounds @p index.
 */
const void *array_list_view_get_element(array_list_view_t view, i32 index);

/**
 * @brief Typed element getters.
 *
 * The typedefs below alias the view type for readable signatures; every getter
 * accepts a view of a list created with any element size. A getter returns a
 * zero/false/NULL sentinel for a view of a NULL list, an out-of-bounds index,
 * or an element smaller than the value type.
 */

typedef array_list_view_t array_list_view_i8_t;
typedef array_list_view_t array_list_view_u8_t;
typedef array_list_view_t array_list_view_i16_t;
typedef array_list_view_t array_list_view_u16_t;
typedef array_list_view_t array_list_view_i32_t;
typedef array_list_view_t array_list_view_u32_t;
typedef array_list_view_t array_list_view_i64_t;
typedef array_list_view_t array_list_view_u64_t;
typedef array_list_view_t array_list_view_f32_t;
typedef array_list_view_t array_list_view_f64_t;
typedef array_list_view_t array_list_view_bool_t;
typedef array_list_view_t array_list_view_ptr_t;

i8 array_list_view_get_i8(array_list_view_i8_t view, i32 index);
u8 array_list_view_get_u8(array_list_view_u8_t view, i32 index);
i16 array_list_view_get_i16(array_list_view_i16_t view, i32 index);
u16 array_list_view_get_u16(array_list_view_u16_t view, i32 index);
i32 array_list_view_get_i32(array_list_view_i32_t view, i32 index);
u32 array_list_view_get_u32(array_list_view_u32_t view, i32 index);
i64 array_list_view_get_i64(array_list_view_i64_t view, i32 index);
u64 array_list_view_get_u64(array_list_view_u64_t view, i32 index);
f32 array_list_view_get_f32(array_list_view_f32_t view, i32 index);
f64 array_list_view_get_f64(array_list_view_f64_t view, i32 index);
bool array_list_view_get_bool(array_list_view_bool_t view, i32 index);
void *array_list_view_get_ptr(array_list_view_ptr_t view, i32 index);

#ifdef __cplusplus
}
#endif

#endif // ARRAY_LIST_VIEW_H
