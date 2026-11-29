#include "array_list_view.h"
#include "array_list.h"
#include "array_list_shared.h"
#include <stddef.h>

array_list_view_t array_list_as_view(array_list_t list)
{
    return (array_list_view_t){.list = list};
}

/* The vtable takes a mutable handle because it is shared with the mutating
 * facade. Dropping const here is safe: the view only ever dispatches to
 * operations that read. */
static array_list_t array_list_view_handle(array_list_view_t view)
{
    return (array_list_t)view.list;
}

i32 array_list_view_get_length(array_list_view_t view)
{
    return array_list_get_length(array_list_view_handle(view));
}

size_t array_list_view_get_element_size(array_list_view_t view)
{
    return array_list_get_element_size(array_list_view_handle(view));
}

const void *array_list_view_get_element(array_list_view_t view, i32 index)
{
    return array_list_get_element(array_list_view_handle(view), index);
}

/* Each getter forwards to the matching array_list_get_*(), so a view reports
 * exactly the same values and failure sentinels as the list itself. */
#define DEFINE_ARRAY_LIST_VIEW_GETTER(suffix, type)                              \
    type array_list_view_get_##suffix(array_list_view_##suffix##_t view, i32 index) \
    {                                                                            \
        return array_list_get_##suffix(array_list_view_handle(view), index);      \
    }

DEFINE_ARRAY_LIST_VIEW_GETTER(i8, i8)
DEFINE_ARRAY_LIST_VIEW_GETTER(u8, u8)
DEFINE_ARRAY_LIST_VIEW_GETTER(i16, i16)
DEFINE_ARRAY_LIST_VIEW_GETTER(u16, u16)
DEFINE_ARRAY_LIST_VIEW_GETTER(i32, i32)
DEFINE_ARRAY_LIST_VIEW_GETTER(u32, u32)
DEFINE_ARRAY_LIST_VIEW_GETTER(i64, i64)
DEFINE_ARRAY_LIST_VIEW_GETTER(u64, u64)
DEFINE_ARRAY_LIST_VIEW_GETTER(f32, f32)
DEFINE_ARRAY_LIST_VIEW_GETTER(f64, f64)
DEFINE_ARRAY_LIST_VIEW_GETTER(bool, bool)
DEFINE_ARRAY_LIST_VIEW_GETTER(ptr, void *)
