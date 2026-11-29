
#ifndef STANDARD_ARRAY_LIST_H
#define STANDARD_ARRAY_LIST_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "array_list.h"
#include "crox_types.h"
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Create a standard array list.
 *
 * Allocates a list of @p length zeroed elements, each @p typeSize bytes. The
 * backing store is always sized exactly to the current length: every
 * successful length change (resize, append, clear) allocates a fresh store,
 * copies the surviving elements across, and frees the old one. An empty list
 * holds no allocation. Use this entry point to store an arbitrary element
 * type; the typed array_list_init_*() helpers below cover the built-in
 * variants. On success @p out receives the new handle.
 *
 * @param[out] out      Receives the list handle; set to NULL on failure.
 *                      Must not be NULL.
 * @param[in]  length   Initial number of elements; must not be negative.
 * @param[in]  typeSize Size of one element in bytes; must be greater than 0.
 * @retval RC_OK              List created.
 * @retval RC_BAD_INPUT_ARG   @p out is NULL, @p length is negative,
 *                            @p typeSize is 0, or the total size would
 *                            overflow.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed.
 */
rc_t array_list_init(array_list_t *out, i32 length, size_t typeSize);

/**
 * @brief Create a standard array list holding a copy of another list.
 *
 * The new list has @p source's length and element size, and an independent
 * copy of every element; later changes to either list do not affect the other.
 * @p source may be a view of a list of any implementation, so pass
 * array_list_as_view(list) to copy a list you own. A pointer element is copied
 * as a pointer value, not the data it points to. On success @p out receives
 * the new handle, which has the standard resize behavior and is freed with
 * array_list_free().
 *
 * @param[out] out    Receives the list handle; set to NULL on failure.
 *                    Must not be NULL.
 * @param[in]  source List to copy.
 * @retval RC_OK              List created.
 * @retval RC_BAD_INPUT_ARG   @p out is NULL or @p source is a view of a NULL
 *                            list.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed.
 */
rc_t array_list_init_copy(array_list_t *out, array_list_view_t source);

/**
 * @brief Create a standard array list of a built-in variant.
 *
 * Each helper is a thin wrapper over array_list_init() that supplies the
 * element size of its variant, e.g. array_list_init_i32() uses
 * sizeof(int32_t). They share the same validation and return codes.
 *
 * @param[out] out    Receives the list handle; set to NULL on failure.
 * @param[in]  length Initial number of elements; must not be negative.
 * @retval RC_OK              List created.
 * @retval RC_BAD_INPUT_ARG   @p out is NULL or @p length is negative.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed.
 */
rc_t array_list_init_i8(array_list_t *out, i32 length);
rc_t array_list_init_u8(array_list_t *out, i32 length);
rc_t array_list_init_i16(array_list_t *out, i32 length);
rc_t array_list_init_u16(array_list_t *out, i32 length);
rc_t array_list_init_i32(array_list_t *out, i32 length);
rc_t array_list_init_u32(array_list_t *out, i32 length);
rc_t array_list_init_i64(array_list_t *out, i32 length);
rc_t array_list_init_u64(array_list_t *out, i32 length);
rc_t array_list_init_f32(array_list_t *out, i32 length);
rc_t array_list_init_f64(array_list_t *out, i32 length);
rc_t array_list_init_bool(array_list_t *out, i32 length);
rc_t array_list_init_ptr(array_list_t *out, i32 length);

#ifdef __cplusplus
}
#endif

#endif // STANDARD_ARRAY_LIST_H
