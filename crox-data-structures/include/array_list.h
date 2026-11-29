
#ifndef ARRAY_LIST_H
#define ARRAY_LIST_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "array_list_view.h"
#include "crox_types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Opaque handle to an array list.
 *
 * An array list stores fixed-size elements contiguously and can grow or shrink
 * at runtime. The element size is fixed when the list is created; every read
 * and write must use an accessor whose value type is no larger than that
 * element size. Indices are 0-based.
 *
 * How the backing store is managed depends on the implementation the list was
 * created with: a greedy list (array_list_init_greedy()) grows its capacity
 * geometrically and keeps it when the list shrinks, while a standard list
 * (array_list_init()) reallocates to the exact size on every length change.
 * In both cases elements below the smaller of the old and new length keep
 * their values, and newly exposed elements read as zero.
 *
 * To hand a list to code that must not modify it, pass
 * array_list_as_view(list) instead (see array_list_view.h).
 */
typedef void *array_list_t;

/**
 * @brief Get a read-only view of a list.
 *
 * The view shares the list's storage, so it always reflects the list's current
 * contents and must not outlive it. No allocation is made.
 *
 * @param[in] list List handle, may be NULL (yields a view of an empty list).
 * @return Read-only view of @p list.
 */
array_list_view_t array_list_as_view(array_list_t list);

/**
 * @brief Get the number of elements in a list.
 *
 * @param[in] list List handle, may be NULL.
 * @return Element count, or 0 if @p list is NULL.
 */
i32 array_list_get_length(array_list_t list);

/**
 * @brief Get the size of one element in bytes.
 *
 * @param[in] list List handle, may be NULL.
 * @return Element size the list was created with, or 0 if @p list is NULL.
 */
size_t array_list_get_element_size(array_list_t list);

/**
 * @brief Change the number of elements in a list.
 *
 * Elements below min(old length, @p length) are preserved; elements added by
 * growing the list are zeroed.
 *
 * @param[in] list   List handle, may be NULL.
 * @param[in] length New element count; must not be negative.
 * @retval RC_OK              Resize succeeded.
 * @retval RC_NOT_INITIALIZED @p list is NULL.
 * @retval RC_BAD_INPUT_ARG   @p length is negative, or the resulting size
 *                            would overflow.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed; the list is left unchanged.
 */
rc_t array_list_resize(array_list_t list, i32 length);

/**
 * @brief Append one element to the end of a list.
 *
 * Copies the list's element size in bytes from @p element. Use this to append
 * an arbitrary element type; the typed array_list_append_*() helpers below
 * cover the built-in variants.
 *
 * @param[in] list    List handle, may be NULL.
 * @param[in] element Bytes of the new element, or NULL to append a zeroed one.
 * @retval RC_OK              Element appended.
 * @retval RC_NOT_INITIALIZED @p list is NULL.
 * @retval RC_NOT_ALLOWED     The list already holds INT32_MAX elements.
 * @retval RC_BAD_INPUT_ARG   The resulting size would overflow.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed; the list is left unchanged.
 */
rc_t array_list_append(array_list_t list, const void *element);

/**
 * @brief Create a new list holding a copy of another list.
 *
 * The copy uses the same implementation as @p source (a copy of a greedy list
 * is greedy, a copy of a standard list is standard), so the caller need not
 * know which it is. It has @p source's length and element size, and an
 * independent copy of every element; later changes to either list do not
 * affect the other. A pointer element is copied as a pointer value, not the
 * data it points to. To copy into a specific implementation instead, use
 * array_list_init_copy() or array_list_init_greedy_copy().
 *
 * @param[out] out    Receives the new list handle; set to NULL on failure.
 *                    Must not be NULL. Free it with array_list_free().
 * @param[in]  source List to copy.
 * @retval RC_OK              List created.
 * @retval RC_BAD_INPUT_ARG   @p out or @p source is NULL.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed.
 */
rc_t array_list_copy(array_list_t *out, array_list_t source);

/**
 * @brief Create a new list holding a copy of the list behind a view.
 *
 * Behaves exactly like array_list_copy(), for code that holds only a
 * read-only view: the copy uses the same implementation as the viewed list
 * and is independent of it.
 *
 * @param[out] out    Receives the new list handle; set to NULL on failure.
 *                    Must not be NULL. Free it with array_list_free().
 * @param[in]  source View of the list to copy.
 * @retval RC_OK              List created.
 * @retval RC_BAD_INPUT_ARG   @p out is NULL or @p source is a view of a NULL
 *                            list.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed.
 */
rc_t array_list_copy_from_view(array_list_t *out, array_list_view_t source);

/**
 * @brief Remove every element from a list.
 *
 * Equivalent to array_list_resize(list, 0).
 *
 * @param[in] list List handle, may be NULL.
 * @retval RC_OK              List cleared.
 * @retval RC_NOT_INITIALIZED @p list is NULL.
 */
rc_t array_list_clear(array_list_t list);

/**
 * @brief Free a list and its backing store.
 *
 * Safe to call with NULL. Calling this twice on the same handle is undefined.
 *
 * @param[in] list List handle, may be NULL.
 */
void array_list_free(array_list_t list);

/**
 * @brief Get a pointer to an element's raw bytes.
 *
 * Returns a pointer into the list's backing store at the start of element
 * @p index. Cast it to the element type the list was created with, e.g. a list
 * created with sizeof(MyStruct) yields a MyStruct *, to read or mutate the
 * element in place without a copy.
 *
 * The pointer aliases the backing store, so it is invalidated by any
 * array_list_resize(), array_list_append() or array_list_clear() that
 * reallocates.
 *
 * @param[in] list  List handle, may be NULL.
 * @param[in] index Element index.
 * @return Pointer to the element's bytes, or NULL if @p list is NULL or
 *         @p index is out of bounds.
 */
void *array_list_get_element(array_list_t list, i32 index);

/**
 * @brief Typed element accessors.
 *
 * The typedefs below alias the base list handle for readable signatures; every
 * accessor accepts a list created with any element size. A getter returns a
 * zero/false/NULL sentinel when @p list is NULL, the index is out of bounds, or
 * the element is smaller than the value type. A setter or appender returns
 * RC_NOT_INITIALIZED for a NULL handle, RC_BAD_INPUT_ARG when the index is out
 * of bounds or the value type is larger than the element, and RC_OK on
 * success. An appender can also fail as array_list_append() does.
 */

typedef array_list_t array_list_i8_t;
typedef array_list_t array_list_u8_t;
typedef array_list_t array_list_i16_t;
typedef array_list_t array_list_u16_t;
typedef array_list_t array_list_i32_t;
typedef array_list_t array_list_u32_t;
typedef array_list_t array_list_i64_t;
typedef array_list_t array_list_u64_t;
typedef array_list_t array_list_f32_t;
typedef array_list_t array_list_f64_t;
typedef array_list_t array_list_bool_t;
typedef array_list_t array_list_ptr_t;

i8 array_list_get_i8(array_list_i8_t list, i32 index);
rc_t array_list_set_i8(array_list_i8_t list, i32 index, i8 v);
rc_t array_list_append_i8(array_list_i8_t list, i8 v);

u8 array_list_get_u8(array_list_u8_t list, i32 index);
rc_t array_list_set_u8(array_list_u8_t list, i32 index, u8 v);
rc_t array_list_append_u8(array_list_u8_t list, u8 v);

i16 array_list_get_i16(array_list_i16_t list, i32 index);
rc_t array_list_set_i16(array_list_i16_t list, i32 index, i16 v);
rc_t array_list_append_i16(array_list_i16_t list, i16 v);

u16 array_list_get_u16(array_list_u16_t list, i32 index);
rc_t array_list_set_u16(array_list_u16_t list, i32 index, u16 v);
rc_t array_list_append_u16(array_list_u16_t list, u16 v);

i32 array_list_get_i32(array_list_i32_t list, i32 index);
rc_t array_list_set_i32(array_list_i32_t list, i32 index, i32 v);
rc_t array_list_append_i32(array_list_i32_t list, i32 v);

u32 array_list_get_u32(array_list_u32_t list, i32 index);
rc_t array_list_set_u32(array_list_u32_t list, i32 index, u32 v);
rc_t array_list_append_u32(array_list_u32_t list, u32 v);

i64 array_list_get_i64(array_list_i64_t list, i32 index);
rc_t array_list_set_i64(array_list_i64_t list, i32 index, i64 v);
rc_t array_list_append_i64(array_list_i64_t list, i64 v);

u64 array_list_get_u64(array_list_u64_t list, i32 index);
rc_t array_list_set_u64(array_list_u64_t list, i32 index, u64 v);
rc_t array_list_append_u64(array_list_u64_t list, u64 v);

f32 array_list_get_f32(array_list_f32_t list, i32 index);
rc_t array_list_set_f32(array_list_f32_t list, i32 index, f32 v);
rc_t array_list_append_f32(array_list_f32_t list, f32 v);

f64 array_list_get_f64(array_list_f64_t list, i32 index);
rc_t array_list_set_f64(array_list_f64_t list, i32 index, f64 v);
rc_t array_list_append_f64(array_list_f64_t list, f64 v);

bool array_list_get_bool(array_list_bool_t list, i32 index);
rc_t array_list_set_bool(array_list_bool_t list, i32 index, bool v);
rc_t array_list_append_bool(array_list_bool_t list, bool v);

void *array_list_get_ptr(array_list_ptr_t list, i32 index);
rc_t array_list_set_ptr(array_list_ptr_t list, i32 index, const void *v);
rc_t array_list_append_ptr(array_list_ptr_t list, const void *v);

#ifdef __cplusplus
}
#endif

#endif // ARRAY_LIST_H
