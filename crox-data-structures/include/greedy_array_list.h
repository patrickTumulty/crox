
#ifndef GREEDY_ARRAY_LIST_H
#define GREEDY_ARRAY_LIST_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "array_list.h"
#include "crox_types.h"
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Create a greedy array list.
 *
 * Allocates a list of @p length zeroed elements, each @p typeSize bytes. The
 * backing store only ever grows: when a length change needs more room the
 * capacity at least doubles, so a run of appends costs amortised O(1), and
 * shrinking or clearing keeps the allocation for reuse. The store is released
 * only by array_list_free(). Use this entry point to store an arbitrary element
 * type; the typed array_list_init_greedy_*() helpers below cover the built-in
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
rc_t array_list_init_greedy(array_list_t *out, i32 length, size_t typeSize);

/**
 * @brief Create a greedy array list holding a copy of another list.
 *
 * The new list has @p source's length and element size, and an independent
 * copy of every element; later changes to either list do not affect the other.
 * @p source may be a view of a list of any implementation, so pass
 * array_list_as_view(list) to copy a list you own. A pointer element is copied
 * as a pointer value, not the data it points to. On success @p out receives
 * the new handle, which starts with capacity for exactly @p source's
 * elements, has the greedy resize behavior, and is freed with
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
rc_t array_list_init_greedy_copy(array_list_t *out, array_list_view_t source);

/**
 * @brief Create a greedy array list of a built-in variant.
 *
 * Each helper is a thin wrapper over array_list_init_greedy() that supplies
 * the element size of its variant, e.g. array_list_init_greedy_i32() uses
 * sizeof(int32_t). They share the same validation and return codes.
 *
 * @param[out] out    Receives the list handle; set to NULL on failure.
 * @param[in]  length Initial number of elements; must not be negative.
 * @retval RC_OK              List created.
 * @retval RC_BAD_INPUT_ARG   @p out is NULL or @p length is negative.
 * @retval RC_MEM_ALLOC_ERROR Allocation failed.
 */
rc_t array_list_init_greedy_i8(array_list_t *out, i32 length);
rc_t array_list_init_greedy_u8(array_list_t *out, i32 length);
rc_t array_list_init_greedy_i16(array_list_t *out, i32 length);
rc_t array_list_init_greedy_u16(array_list_t *out, i32 length);
rc_t array_list_init_greedy_i32(array_list_t *out, i32 length);
rc_t array_list_init_greedy_u32(array_list_t *out, i32 length);
rc_t array_list_init_greedy_i64(array_list_t *out, i32 length);
rc_t array_list_init_greedy_u64(array_list_t *out, i32 length);
rc_t array_list_init_greedy_f32(array_list_t *out, i32 length);
rc_t array_list_init_greedy_f64(array_list_t *out, i32 length);
rc_t array_list_init_greedy_bool(array_list_t *out, i32 length);
rc_t array_list_init_greedy_ptr(array_list_t *out, i32 length);

#ifdef __cplusplus
}
#endif

#endif // GREEDY_ARRAY_LIST_H
