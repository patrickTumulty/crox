
#include "array_list.h"
#include "array_list_view.h"
#include "crox_types.h"
#include "greedy_array_list.h"
#include "greedy_matrix.h"
#include "ipv4_address.h"
#include "matrix.h"
#include "munit.h"
#include "standard_array_list.h"
#include "standard_matrix.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Every test in this suite runs once per implementation. The only thing that
 * varies is which initializer is used: the rest of the API is shared, so the
 * same assertions must hold for both the greedy and standard matrices. */
static MunitParameterEnum test_params[] = {
    {(char *)"impl", (char *[]){(char *)"greedy", (char *)"standard", NULL}},
    {NULL,           NULL                                                  },
};

/* Signature shared by every typed (per-variant) initializer. */
typedef rc_t (*matrix_init_fn)(matrix_t *out, int32_t height, int32_t width);

/* Pick the typed initializer for @p token on the named implementation. */
static matrix_init_fn variant_init(const char *impl, const char *token)
{
    bool standard = strcmp(impl, "standard") == 0;
    if (strcmp(token, "i8") == 0)
        return standard ? matrix_init_i8 : matrix_init_greedy_i8;
    if (strcmp(token, "u8") == 0)
        return standard ? matrix_init_u8 : matrix_init_greedy_u8;
    if (strcmp(token, "i16") == 0)
        return standard ? matrix_init_i16 : matrix_init_greedy_i16;
    if (strcmp(token, "u16") == 0)
        return standard ? matrix_init_u16 : matrix_init_greedy_u16;
    if (strcmp(token, "i32") == 0)
        return standard ? matrix_init_i32 : matrix_init_greedy_i32;
    if (strcmp(token, "u32") == 0)
        return standard ? matrix_init_u32 : matrix_init_greedy_u32;
    if (strcmp(token, "i64") == 0)
        return standard ? matrix_init_i64 : matrix_init_greedy_i64;
    if (strcmp(token, "u64") == 0)
        return standard ? matrix_init_u64 : matrix_init_greedy_u64;
    if (strcmp(token, "f32") == 0)
        return standard ? matrix_init_f32 : matrix_init_greedy_f32;
    if (strcmp(token, "f64") == 0)
        return standard ? matrix_init_f64 : matrix_init_greedy_f64;
    if (strcmp(token, "bool") == 0)
        return standard ? matrix_init_bool : matrix_init_greedy_bool;
    if (strcmp(token, "ptr") == 0)
        return standard ? matrix_init_ptr : matrix_init_greedy_ptr;
    return NULL;
}

/* Create a matrix on the named implementation through the untyped entry point.
 * Only needed for a cell type that has no built-in variant, such as a struct. */
static rc_t init_generic(const char *impl, matrix_t *out, int32_t height, int32_t width, size_t typeSize)
{
    if (strcmp(impl, "standard") == 0)
        return matrix_init(out, height, width, typeSize);
    return matrix_init_greedy(out, height, width, typeSize);
}

/* Basic creation: a matrix reports the dimensions it was created with. */
static MunitResult test_create(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_i32_t mat = NULL;
    munit_assert_int(variant_init(impl, "i32")(&mat, 10, 20), ==, RC_OK);
    munit_assert_not_null(mat);
    munit_assert_int32(matrix_get_height(mat), ==, 10);
    munit_assert_int32(matrix_get_width(mat), ==, 20);
    matrix_free(mat);
    return MUNIT_OK;
}

/* Dimension queries on a NULL matrix are safe and report zero. */
static MunitResult test_dimensions_null(const MunitParameter params[], void *user_data)
{
    (void)params;
    (void)user_data;

    munit_assert_int32(matrix_get_width(NULL), ==, 0);
    munit_assert_int32(matrix_get_height(NULL), ==, 0);
    return MUNIT_OK;
}

/* int32_t values written anywhere in the matrix can be read back. */
static MunitResult test_get_set_int32(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    const int32_t height = 5;
    const int32_t width = 7;
    matrix_i32_t mat = NULL;
    munit_assert_int(variant_init(impl, "i32")(&mat, height, width), ==, RC_OK);
    munit_assert_not_null(mat);

    int32_t counter = 0;
    for (int32_t y = 0; y < height; y++)
    {
        for (int32_t x = 0; x < width; x++)
        {
            munit_assert_int(matrix_set_i32(mat, x, y, counter++), ==, RC_OK);
        }
    }

    counter = 0;
    for (int32_t y = 0; y < height; y++)
    {
        for (int32_t x = 0; x < width; x++)
        {
            munit_assert_int32(matrix_get_i32(mat, x, y), ==, counter++);
        }
    }

    matrix_free(mat);
    return MUNIT_OK;
}

/* 8-bit signed and unsigned integers. */
static MunitResult test_get_set_8bit(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_i8_t mat = NULL;
    munit_assert_int(variant_init(impl, "i8")(&mat, 2, 2), ==, RC_OK);
    munit_assert_not_null(mat);

    munit_assert_int(matrix_set_i8(mat, 0, 0, INT8_C(-128)), ==, RC_OK);
    munit_assert_int(matrix_set_i8(mat, 1, 1, INT8_C(127)), ==, RC_OK);
    munit_assert_int8(matrix_get_i8(mat, 0, 0), ==, INT8_C(-128));
    munit_assert_int8(matrix_get_i8(mat, 1, 1), ==, INT8_C(127));

    matrix_free(mat);

    matrix_u8_t umat = NULL;
    munit_assert_int(variant_init(impl, "u8")(&umat, 2, 2), ==, RC_OK);
    munit_assert_not_null(umat);

    munit_assert_int(matrix_set_u8(umat, 0, 0, UINT8_C(0)), ==, RC_OK);
    munit_assert_int(matrix_set_u8(umat, 1, 1, UINT8_C(255)), ==, RC_OK);
    munit_assert_uint8(matrix_get_u8(umat, 0, 0), ==, UINT8_C(0));
    munit_assert_uint8(matrix_get_u8(umat, 1, 1), ==, UINT8_C(255));

    matrix_free(umat);
    return MUNIT_OK;
}

/* 16-bit signed and unsigned integers. */
static MunitResult test_get_set_16bit(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_i16_t mat = NULL;
    munit_assert_int(variant_init(impl, "i16")(&mat, 2, 2), ==, RC_OK);
    munit_assert_not_null(mat);

    munit_assert_int(matrix_set_i16(mat, 0, 0, INT16_C(-32768)), ==, RC_OK);
    munit_assert_int(matrix_set_i16(mat, 1, 1, INT16_C(32767)), ==, RC_OK);
    munit_assert_int16(matrix_get_i16(mat, 0, 0), ==, INT16_C(-32768));
    munit_assert_int16(matrix_get_i16(mat, 1, 1), ==, INT16_C(32767));

    matrix_free(mat);

    matrix_u16_t umat = NULL;
    munit_assert_int(variant_init(impl, "u16")(&umat, 2, 2), ==, RC_OK);
    munit_assert_not_null(umat);

    munit_assert_int(matrix_set_u16(umat, 0, 0, UINT16_C(0)), ==, RC_OK);
    munit_assert_int(matrix_set_u16(umat, 1, 1, UINT16_C(65535)), ==, RC_OK);
    munit_assert_uint16(matrix_get_u16(umat, 0, 0), ==, UINT16_C(0));
    munit_assert_uint16(matrix_get_u16(umat, 1, 1), ==, UINT16_C(65535));

    matrix_free(umat);
    return MUNIT_OK;
}

/* 32-bit signed/unsigned integers and float. */
static MunitResult test_get_set_32bit(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_i32_t imat = NULL;
    munit_assert_int(variant_init(impl, "i32")(&imat, 2, 2), ==, RC_OK);
    munit_assert_not_null(imat);

    munit_assert_int(matrix_set_i32(imat, 0, 0, INT32_C(-2147483647)), ==, RC_OK);
    munit_assert_int(matrix_set_i32(imat, 1, 1, INT32_C(2147483647)), ==, RC_OK);
    munit_assert_int32(matrix_get_i32(imat, 0, 0), ==, INT32_C(-2147483647));
    munit_assert_int32(matrix_get_i32(imat, 1, 1), ==, INT32_C(2147483647));

    matrix_free(imat);

    matrix_u32_t umat = NULL;
    munit_assert_int(variant_init(impl, "u32")(&umat, 2, 2), ==, RC_OK);
    munit_assert_not_null(umat);

    munit_assert_int(matrix_set_u32(umat, 0, 0, UINT32_C(0)), ==, RC_OK);
    munit_assert_int(matrix_set_u32(umat, 1, 1, UINT32_C(4294967295)), ==, RC_OK);
    munit_assert_uint32(matrix_get_u32(umat, 0, 0), ==, UINT32_C(0));
    munit_assert_uint32(matrix_get_u32(umat, 1, 1), ==, UINT32_C(4294967295));

    matrix_free(umat);

    matrix_f32_t fmat = NULL;
    munit_assert_int(variant_init(impl, "f32")(&fmat, 2, 2), ==, RC_OK);
    munit_assert_not_null(fmat);

    munit_assert_int(matrix_set_f32(fmat, 0, 0, -3.14159265f), ==, RC_OK);
    munit_assert_int(matrix_set_f32(fmat, 1, 1, 3.14159265f), ==, RC_OK);
    munit_assert_float(matrix_get_f32(fmat, 0, 0), ==, -3.14159265f);
    munit_assert_float(matrix_get_f32(fmat, 1, 1), ==, 3.14159265f);

    matrix_free(fmat);
    return MUNIT_OK;
}

/* 64-bit signed/unsigned integers and double. */
static MunitResult test_get_set_64bit(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_i64_t lmat = NULL;
    munit_assert_int(variant_init(impl, "i64")(&lmat, 2, 2), ==, RC_OK);
    munit_assert_not_null(lmat);

    munit_assert_int(matrix_set_i64(lmat, 0, 0, INT64_C(-9223372036854775807)), ==, RC_OK);
    munit_assert_int(matrix_set_i64(lmat, 1, 1, INT64_C(9223372036854775807)), ==, RC_OK);
    munit_assert_int64(matrix_get_i64(lmat, 0, 0), ==, INT64_C(-9223372036854775807));
    munit_assert_int64(matrix_get_i64(lmat, 1, 1), ==, INT64_C(9223372036854775807));

    matrix_free(lmat);

    matrix_u64_t ulmat = NULL;
    munit_assert_int(variant_init(impl, "u64")(&ulmat, 2, 2), ==, RC_OK);
    munit_assert_not_null(ulmat);

    munit_assert_int(matrix_set_u64(ulmat, 0, 0, UINT64_C(0)), ==, RC_OK);
    munit_assert_int(matrix_set_u64(ulmat, 1, 1, UINT64_C(18446744073709551615)), ==, RC_OK);
    munit_assert_uint64(matrix_get_u64(ulmat, 0, 0), ==, UINT64_C(0));
    munit_assert_uint64(matrix_get_u64(ulmat, 1, 1), ==, UINT64_C(18446744073709551615));

    matrix_free(ulmat);

    matrix_f64_t dmat = NULL;
    munit_assert_int(variant_init(impl, "f64")(&dmat, 2, 2), ==, RC_OK);
    munit_assert_not_null(dmat);

    munit_assert_int(matrix_set_f64(dmat, 0, 0, -2.718281828459045), ==, RC_OK);
    munit_assert_int(matrix_set_f64(dmat, 1, 1, 2.718281828459045), ==, RC_OK);
    munit_assert_double(matrix_get_f64(dmat, 0, 0), ==, -2.718281828459045);
    munit_assert_double(matrix_get_f64(dmat, 1, 1), ==, 2.718281828459045);

    matrix_free(dmat);
    return MUNIT_OK;
}

/* Boolean values. */
static MunitResult test_get_set_bool(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_bool_t mat = NULL;
    munit_assert_int(variant_init(impl, "bool")(&mat, 2, 2), ==, RC_OK);
    munit_assert_not_null(mat);

    munit_assert_int(matrix_set_bool(mat, 0, 0, true), ==, RC_OK);
    munit_assert_int(matrix_set_bool(mat, 1, 1, false), ==, RC_OK);
    munit_assert_true(matrix_get_bool(mat, 0, 0));
    munit_assert_false(matrix_get_bool(mat, 1, 1));

    matrix_free(mat);
    return MUNIT_OK;
}

typedef struct
{
    int x;
    int y;
    int sum;
} Point;

/* Pointer values: store, retrieve, and mutate structs through the matrix. */
static MunitResult test_get_set_ptr(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    const int32_t count = 8;
    Point points[8] = {
        {0,  0,  0},
        {1,  2,  0},
        {3,  4,  0},
        {5,  6,  0},
        {7,  8,  0},
        {9,  10, 0},
        {11, 12, 0},
        {13, 14, 0},
    };

    matrix_ptr_t mat = NULL;
    munit_assert_int(variant_init(impl, "ptr")(&mat, 2, 4), ==, RC_OK);
    munit_assert_not_null(mat);

    /* Store pointers to the structs in the matrix. */
    for (int32_t i = 0; i < count; i++)
    {
        int32_t x = i % matrix_get_width(mat);
        int32_t y = i / matrix_get_width(mat);
        munit_assert_int(matrix_set_ptr(mat, x, y, &points[i]), ==, RC_OK);
    }

    /* Retrieve and verify initial values. */
    for (int32_t i = 0; i < count; i++)
    {
        int32_t x = i % matrix_get_width(mat);
        int32_t y = i / matrix_get_width(mat);
        Point *p = matrix_get_ptr(mat, x, y);
        munit_assert_ptr_equal(p, &points[i]);
        munit_assert_int32(p->x, ==, points[i].x);
        munit_assert_int32(p->y, ==, points[i].y);
    }

    /* Mutate the structs through the matrix pointers. */
    for (int32_t i = 0; i < count; i++)
    {
        int32_t x = i % matrix_get_width(mat);
        int32_t y = i / matrix_get_width(mat);
        Point *p = matrix_get_ptr(mat, x, y);
        p->sum = p->x + p->y;
    }

    /* Verify mutations landed in the original structs. */
    for (int32_t i = 0; i < count; i++)
    {
        munit_assert_int32(points[i].sum, ==, points[i].x + points[i].y);
    }

    matrix_free(mat);
    return MUNIT_OK;
}

/* The untyped entry point stores a struct by value; matrix_get_cell() hands
 * back the cell's bytes so the caller can read and write it in place. */
static MunitResult test_get_cell_struct(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_t mat = NULL;
    munit_assert_int(init_generic(impl, &mat, 2, 2, sizeof(Point)), ==, RC_OK);
    munit_assert_not_null(mat);

    for (int32_t y = 0; y < 2; y++)
    {
        for (int32_t x = 0; x < 2; x++)
        {
            Point *p = matrix_get_cell(mat, x, y);
            munit_assert_not_null(p);
            p->x = x;
            p->y = y;
            p->sum = x + y;
        }
    }

    for (int32_t y = 0; y < 2; y++)
    {
        for (int32_t x = 0; x < 2; x++)
        {
            Point *p = matrix_get_cell(mat, x, y);
            munit_assert_int32(p->x, ==, x);
            munit_assert_int32(p->y, ==, y);
            munit_assert_int32(p->sum, ==, x + y);
        }
    }

    /* Out-of-bounds coordinates yield NULL. */
    munit_assert_null(matrix_get_cell(mat, 2, 0));
    munit_assert_null(matrix_get_cell(mat, 0, -1));

    matrix_free(mat);
    return MUNIT_OK;
}

/* Every typed initializer creates a usable matrix of the right dimensions. */
static MunitResult test_init_variants(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    static const char *tokens[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64", "f32", "f64", "bool", "ptr",
    };

    for (size_t i = 0; i < sizeof(tokens) / sizeof(tokens[0]); i++)
    {
        matrix_init_fn init = variant_init(impl, tokens[i]);
        munit_assert_not_null(init);

        matrix_t mat = NULL;
        munit_assert_int(init(&mat, 2, 3), ==, RC_OK);
        munit_assert_not_null(mat);
        munit_assert_int32(matrix_get_height(mat), ==, 2);
        munit_assert_int32(matrix_get_width(mat), ==, 3);
        matrix_free(mat);
    }

    /* A wider accessor is rejected: the cell is only 4 bytes. */
    matrix_i32_t imat = NULL;
    munit_assert_int(variant_init(impl, "i32")(&imat, 2, 2), ==, RC_OK);
    munit_assert_int(matrix_set_i64(imat, 0, 0, INT64_C(1)), ==, RC_BAD_INPUT_ARG);
    matrix_free(imat);

    /* Invalid arguments are rejected by the typed initializers too. */
    matrix_init_fn init_i32 = variant_init(impl, "i32");
    munit_assert_int(init_i32(NULL, 2, 2), ==, RC_BAD_INPUT_ARG);
    matrix_i32_t bad = NULL;
    munit_assert_int(init_i32(&bad, 0, 2), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);

    return MUNIT_OK;
}

/* Resizing changes the reported dimensions and new cells are usable. */
static MunitResult test_resize(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_i32_t mat = NULL;
    munit_assert_int(variant_init(impl, "i32")(&mat, 2, 3), ==, RC_OK);
    munit_assert_not_null(mat);
    munit_assert_int32(matrix_get_height(mat), ==, 2);
    munit_assert_int32(matrix_get_width(mat), ==, 3);

    munit_assert_int(matrix_set_i32(mat, 2, 1, 77), ==, RC_OK);

    munit_assert_int(matrix_resize(mat, 5, 7), ==, RC_OK);
    munit_assert_int32(matrix_get_height(mat), ==, 5);
    munit_assert_int32(matrix_get_width(mat), ==, 7);

    /* A standard matrix frees and reallocates on resize, so old contents are
     * gone. A greedy matrix makes no such promise, so only check the standard. */
    if (strcmp(impl, "standard") == 0)
    {
        munit_assert_int32(matrix_get_i32(mat, 2, 1), ==, 0);
    }

    /* Writing and reading inside the new bounds works. */
    munit_assert_int(matrix_set_i32(mat, 6, 4, 12345), ==, RC_OK);
    munit_assert_int32(matrix_get_i32(mat, 6, 4), ==, 12345);

    /* Resizing smaller also reports the new dimensions. */
    munit_assert_int(matrix_resize(mat, 1, 1), ==, RC_OK);
    munit_assert_int32(matrix_get_height(mat), ==, 1);
    munit_assert_int32(matrix_get_width(mat), ==, 1);

    matrix_free(mat);
    return MUNIT_OK;
}

/* Free is safe for valid matrices and for NULL. */
static MunitResult test_free_null(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_free(NULL);

    matrix_i32_t mat = NULL;
    munit_assert_int(variant_init(impl, "i32")(&mat, 1, 1), ==, RC_OK);
    munit_assert_not_null(mat);
    matrix_free(mat);

    return MUNIT_OK;
}

/* NULL handles are rejected by action functions and answered safely by the
 * query functions. */
static MunitResult test_null_safety(const MunitParameter params[], void *user_data)
{
    (void)params;
    (void)user_data;

    matrix_free(NULL);

    munit_assert_int(matrix_resize(NULL, 5, 5), ==, RC_NOT_INITIALIZED);
    munit_assert_int(matrix_set_i32(NULL, 0, 0, 1), ==, RC_NOT_INITIALIZED);

    munit_assert_int32(matrix_get_width(NULL), ==, 0);
    munit_assert_int32(matrix_get_height(NULL), ==, 0);
    munit_assert_int32(matrix_get_i32(NULL, 0, 0), ==, 0);
    munit_assert_int8(matrix_get_i8(NULL, 0, 0), ==, 0);
    munit_assert_uint8(matrix_get_u8(NULL, 0, 0), ==, 0);
    munit_assert_int16(matrix_get_i16(NULL, 0, 0), ==, 0);
    munit_assert_uint16(matrix_get_u16(NULL, 0, 0), ==, 0);
    munit_assert_uint32(matrix_get_u32(NULL, 0, 0), ==, 0);
    munit_assert_int64(matrix_get_i64(NULL, 0, 0), ==, 0);
    munit_assert_uint64(matrix_get_u64(NULL, 0, 0), ==, 0);
    munit_assert_float(matrix_get_f32(NULL, 0, 0), ==, 0.0f);
    munit_assert_double(matrix_get_f64(NULL, 0, 0), ==, 0.0);
    munit_assert_false(matrix_get_bool(NULL, 0, 0));
    munit_assert_null(matrix_get_ptr(NULL, 0, 0));
    munit_assert_null(matrix_get_cell(NULL, 0, 0));

    return MUNIT_OK;
}

/* Input validation, bounds checks and element-size guards. */
static MunitResult test_errors(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    matrix_init_fn init_i32 = variant_init(impl, "i32");

    /* Init guards. */
    munit_assert_int(init_i32(NULL, 2, 2), ==, RC_BAD_INPUT_ARG);
    matrix_i32_t mat = NULL;
    munit_assert_int(init_i32(&mat, 0, 2), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(init_i32(&mat, 2, 0), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(init_i32(&mat, -1, 2), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(mat);

    /* The untyped entry point also rejects a zero cell size. */
    matrix_t generic = NULL;
    munit_assert_int(init_generic(impl, &generic, 2, 2, 0), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(generic);

    /* Bounds checks on set and get. */
    munit_assert_int(init_i32(&mat, 2, 2), ==, RC_OK);
    munit_assert_not_null(mat);

    munit_assert_int(matrix_set_i32(mat, 2, 0, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(matrix_set_i32(mat, 0, 2, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(matrix_set_i32(mat, -1, 0, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int32(matrix_get_i32(mat, 2, 0), ==, 0);
    munit_assert_int32(matrix_get_i32(mat, 0, -1), ==, 0);
    matrix_free(mat);

    /* Accessor value larger than the element size is rejected. */
    matrix_u8_t tiny = NULL;
    munit_assert_int(variant_init(impl, "u8")(&tiny, 2, 2), ==, RC_OK);
    munit_assert_not_null(tiny);
    munit_assert_int(matrix_set_i32(tiny, 0, 0, 5), ==, RC_BAD_INPUT_ARG);
    munit_assert_int32(matrix_get_i32(tiny, 0, 0), ==, 0);
    matrix_free(tiny);

    /* Resize guards leave the matrix unchanged. */
    matrix_i32_t rmat = NULL;
    munit_assert_int(init_i32(&rmat, 2, 2), ==, RC_OK);
    munit_assert_int(matrix_resize(rmat, 0, 2), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(matrix_resize(rmat, 2, 0), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(matrix_resize(rmat, -1, 2), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(matrix_resize(NULL, 2, 2), ==, RC_NOT_INITIALIZED);
    munit_assert_int32(matrix_get_height(rmat), ==, 2);
    munit_assert_int32(matrix_get_width(rmat), ==, 2);
    matrix_free(rmat);

    return MUNIT_OK;
}

/* Octet members and the 32 bit word view share the same storage. */
static MunitResult test_ipv4_octets(const MunitParameter params[], void *user_data)
{
    (void)params;
    (void)user_data;

    ipv4_address_t address = ipv4(127, 11, 22, 33);
    munit_assert_uint8(address.o3, ==, 127);
    munit_assert_uint8(address.o2, ==, 11);
    munit_assert_uint8(address.o1, ==, 22);
    munit_assert_uint8(address.o0, ==, 33);
    /* The word view stores the octets in declaration order, o3 first. */
    munit_assert_uint32(address.ip, ==, (UINT32_C(127) << 0) | (UINT32_C(11) << 8) | (UINT32_C(22) << 16) | 33U << 24);

    /* The word view writes through to the octets. */
    address.ip = 0;
    munit_assert_uint8(address.o3, ==, 0);

    return MUNIT_OK;
}

/* to-string renders the octets as dot-separated decimals. */
static MunitResult test_ipv4_to_string(const MunitParameter params[], void *user_data)
{
    (void)params;
    (void)user_data;

    ipv4_address_t address = {.o3 = 192, .o2 = 168, .o1 = 0, .o0 = 42};
    char buffer[16];
    munit_assert_string_equal(ipv4_address_to_string(address, buffer, sizeof(buffer)), "192.168.0.42");

    munit_assert_string_equal(ipv4_address_to_string((ipv4_address_t){0}, buffer, sizeof(buffer)), "0.0.0.0");
    munit_assert_string_equal(ipv4_address_to_string(ipv4(255, 255, 255, 255), buffer, sizeof(buffer)), "255.255.255.255");

    /* Degraded arguments. A short buffer is still valid: the text is truncated. */
    char tiny[4];
    munit_assert_string_equal(ipv4_address_to_string(address, tiny, sizeof(tiny)), "192");
    munit_assert_null(ipv4_address_to_string(address, NULL, sizeof(buffer)));
    munit_assert_null(ipv4_address_to_string(address, buffer, 0));

    return MUNIT_OK;
}

/* from-string accepts strict dotted-decimal and maps anything else to 0. */
static MunitResult test_ipv4_from_string(const MunitParameter params[], void *user_data)
{
    (void)params;
    (void)user_data;

    ipv4_address_t address = ipv4_address_from_string("192.168.0.42");
    munit_assert_uint8(address.o3, ==, 192);
    munit_assert_uint8(address.o2, ==, 168);
    munit_assert_uint8(address.o1, ==, 0);
    munit_assert_uint8(address.o0, ==, 42);
    munit_assert_uint32(ipv4_address_from_string("255.255.255.255").ip, ==, ipv4(255, 255, 255, 255).ip);
    munit_assert_uint32(ipv4_address_from_string("127.0.0.1").ip, ==, ipv4_localhost.ip);
    munit_assert_uint32(ipv4_address_from_string("0.0.0.0").ip, ==, 0);

    char buffer[16];
    munit_assert_string_equal(ipv4_address_to_string(ipv4_address_from_string("10.20.30.40"), buffer, sizeof(buffer)),
                              "10.20.30.40");

    const char *rejected[] = {
        "",
        "1.2.3",
        "1.2.3.4.5",
        "1..2.3",
        ".1.2.3",
        "1.2.3.",
        "256.1.1.1",
        "1.2.3.1000",
        "4294967297.1.2.3", /* would wrap to 1.1.2.3 through %u */
        "-0.1.2.3",
        "+1.2.3.4",
        " 1.2.3.4",
        "1. 2.3.4",
        "1.2.3.4 ",
        "01.2.3.4",
        "1.2.3.a",
        "0x1.2.3.4",
    };
    for (size_t i = 0; i < sizeof(rejected) / sizeof(rejected[0]); i++)
    {
        munit_logf(MUNIT_LOG_DEBUG, "rejecting \"%s\"", rejected[i]);
        munit_assert_uint32(ipv4_address_from_string(rejected[i]).ip, ==, 0);
    }
    munit_assert_uint32(ipv4_address_from_string(NULL).ip, ==, 0);

    return MUNIT_OK;
}

/* Signature shared by every typed (per-variant) array list initializer. */
typedef rc_t (*array_list_init_fn)(array_list_t *out, int32_t length);

/* Pick the typed array list initializer for @p token on the named
 * implementation. */
static array_list_init_fn array_list_variant_init(const char *impl, const char *token)
{
    bool standard = strcmp(impl, "standard") == 0;
    if (strcmp(token, "i8") == 0)
        return standard ? array_list_init_i8 : array_list_init_greedy_i8;
    if (strcmp(token, "u8") == 0)
        return standard ? array_list_init_u8 : array_list_init_greedy_u8;
    if (strcmp(token, "i16") == 0)
        return standard ? array_list_init_i16 : array_list_init_greedy_i16;
    if (strcmp(token, "u16") == 0)
        return standard ? array_list_init_u16 : array_list_init_greedy_u16;
    if (strcmp(token, "i32") == 0)
        return standard ? array_list_init_i32 : array_list_init_greedy_i32;
    if (strcmp(token, "u32") == 0)
        return standard ? array_list_init_u32 : array_list_init_greedy_u32;
    if (strcmp(token, "i64") == 0)
        return standard ? array_list_init_i64 : array_list_init_greedy_i64;
    if (strcmp(token, "u64") == 0)
        return standard ? array_list_init_u64 : array_list_init_greedy_u64;
    if (strcmp(token, "f32") == 0)
        return standard ? array_list_init_f32 : array_list_init_greedy_f32;
    if (strcmp(token, "f64") == 0)
        return standard ? array_list_init_f64 : array_list_init_greedy_f64;
    if (strcmp(token, "bool") == 0)
        return standard ? array_list_init_bool : array_list_init_greedy_bool;
    if (strcmp(token, "ptr") == 0)
        return standard ? array_list_init_ptr : array_list_init_greedy_ptr;
    return NULL;
}

/* Create an array list on the named implementation through the untyped entry
 * point, for an element type with no built-in variant. */
static rc_t array_list_init_generic(const char *impl, array_list_t *out, int32_t length, size_t typeSize)
{
    if (strcmp(impl, "standard") == 0)
        return array_list_init(out, length, typeSize);
    return array_list_init_greedy(out, length, typeSize);
}

/* A list reports the length it was created with and starts zeroed; a
 * zero-length list is valid. */
static MunitResult test_array_list_create(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    array_list_i32_t list = NULL;
    munit_assert_int(array_list_variant_init(impl, "i32")(&list, 4), ==, RC_OK);
    munit_assert_not_null(list);
    munit_assert_int32(array_list_get_length(list), ==, 4);
    for (i32 i = 0; i < 4; i++)
        munit_assert_int32(array_list_get_i32(list, i), ==, 0);
    array_list_free(list);

    array_list_i32_t empty = NULL;
    munit_assert_int(array_list_variant_init(impl, "i32")(&empty, 0), ==, RC_OK);
    munit_assert_not_null(empty);
    munit_assert_int32(array_list_get_length(empty), ==, 0);
    munit_assert_null(array_list_get_element(empty, 0));
    array_list_free(empty);
    return MUNIT_OK;
}

/* Typed appends grow the list and every value reads back. */
static MunitResult test_array_list_append_get_set(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    array_list_i64_t list = NULL;
    munit_assert_int(array_list_variant_init(impl, "i64")(&list, 0), ==, RC_OK);
    for (i64 i = 0; i < 100; i++)
        munit_assert_int(array_list_append_i64(list, i * 1000000000LL), ==, RC_OK);
    munit_assert_int32(array_list_get_length(list), ==, 100);
    for (i32 i = 0; i < 100; i++)
        munit_assert_int64(array_list_get_i64(list, i), ==, (i64)i * 1000000000LL);

    munit_assert_int(array_list_set_i64(list, 42, -7), ==, RC_OK);
    munit_assert_int64(array_list_get_i64(list, 42), ==, -7);
    array_list_free(list);

    array_list_f64_t doubles = NULL;
    munit_assert_int(array_list_variant_init(impl, "f64")(&doubles, 0), ==, RC_OK);
    munit_assert_int(array_list_append_f64(doubles, 3.25), ==, RC_OK);
    munit_assert_double(array_list_get_f64(doubles, 0), ==, 3.25);
    array_list_free(doubles);

    array_list_bool_t flags = NULL;
    munit_assert_int(array_list_variant_init(impl, "bool")(&flags, 0), ==, RC_OK);
    munit_assert_int(array_list_append_bool(flags, true), ==, RC_OK);
    munit_assert_int(array_list_append_bool(flags, false), ==, RC_OK);
    munit_assert_true(array_list_get_bool(flags, 0));
    munit_assert_false(array_list_get_bool(flags, 1));
    array_list_free(flags);

    int target = 5;
    array_list_ptr_t ptrs = NULL;
    munit_assert_int(array_list_variant_init(impl, "ptr")(&ptrs, 0), ==, RC_OK);
    munit_assert_int(array_list_append_ptr(ptrs, &target), ==, RC_OK);
    munit_assert_int(array_list_append_ptr(ptrs, NULL), ==, RC_OK);
    munit_assert_ptr_equal(array_list_get_ptr(ptrs, 0), &target);
    munit_assert_null(array_list_get_ptr(ptrs, 1));
    array_list_free(ptrs);
    return MUNIT_OK;
}

/* Arbitrary element types are appended by copy and mutated in place. */
static MunitResult test_array_list_struct(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    typedef struct
    {
        i32 id;
        f64 weight;
        char tag[8];
    } item_t;

    array_list_t list = NULL;
    munit_assert_int(array_list_init_generic(impl, &list, 0, sizeof(item_t)), ==, RC_OK);

    item_t first = {.id = 1, .weight = 1.5, .tag = "one"};
    munit_assert_int(array_list_append(list, &first), ==, RC_OK);
    munit_assert_int(array_list_append(list, NULL), ==, RC_OK);
    munit_assert_int32(array_list_get_length(list), ==, 2);

    item_t *stored = (item_t *)array_list_get_element(list, 0);
    munit_assert_not_null(stored);
    munit_assert_int32(stored->id, ==, 1);
    munit_assert_double(stored->weight, ==, 1.5);
    munit_assert_string_equal(stored->tag, "one");

    item_t *zeroed = (item_t *)array_list_get_element(list, 1);
    munit_assert_not_null(zeroed);
    munit_assert_int32(zeroed->id, ==, 0);
    munit_assert_double(zeroed->weight, ==, 0.0);

    zeroed->id = 2;
    munit_assert_int32(((item_t *)array_list_get_element(list, 1))->id, ==, 2);

    array_list_free(list);
    return MUNIT_OK;
}

/* Resizing keeps surviving elements, zeroes new ones, and clear empties the
 * list without invalidating it. */
static MunitResult test_array_list_resize_clear(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    array_list_u16_t list = NULL;
    munit_assert_int(array_list_variant_init(impl, "u16")(&list, 3), ==, RC_OK);
    munit_assert_int(array_list_set_u16(list, 0, 10), ==, RC_OK);
    munit_assert_int(array_list_set_u16(list, 1, 20), ==, RC_OK);
    munit_assert_int(array_list_set_u16(list, 2, 30), ==, RC_OK);

    munit_assert_int(array_list_resize(list, 5), ==, RC_OK);
    munit_assert_int32(array_list_get_length(list), ==, 5);
    munit_assert_uint16(array_list_get_u16(list, 2), ==, 30);
    munit_assert_uint16(array_list_get_u16(list, 3), ==, 0);
    munit_assert_uint16(array_list_get_u16(list, 4), ==, 0);

    munit_assert_int(array_list_resize(list, 2), ==, RC_OK);
    munit_assert_int32(array_list_get_length(list), ==, 2);
    munit_assert_uint16(array_list_get_u16(list, 1), ==, 20);
    munit_assert_uint16(array_list_get_u16(list, 2), ==, 0);

    /* Growing again must not resurrect the element dropped by the shrink. */
    munit_assert_int(array_list_resize(list, 3), ==, RC_OK);
    munit_assert_uint16(array_list_get_u16(list, 2), ==, 0);

    munit_assert_int(array_list_clear(list), ==, RC_OK);
    munit_assert_int32(array_list_get_length(list), ==, 0);
    munit_assert_null(array_list_get_element(list, 0));

    munit_assert_int(array_list_append_u16(list, 99), ==, RC_OK);
    munit_assert_int32(array_list_get_length(list), ==, 1);
    munit_assert_uint16(array_list_get_u16(list, 0), ==, 99);

    array_list_free(list);
    return MUNIT_OK;
}

/* NULL handles are rejected by action functions and answered safely by the
 * query functions. */
static MunitResult test_array_list_null_safety(const MunitParameter params[], void *user_data)
{
    (void)params;
    (void)user_data;

    array_list_free(NULL);
    munit_assert_int32(array_list_get_length(NULL), ==, 0);
    munit_assert_int(array_list_resize(NULL, 1), ==, RC_NOT_INITIALIZED);
    munit_assert_int(array_list_clear(NULL), ==, RC_NOT_INITIALIZED);
    munit_assert_int(array_list_append(NULL, NULL), ==, RC_NOT_INITIALIZED);
    munit_assert_int(array_list_append_i32(NULL, 1), ==, RC_NOT_INITIALIZED);
    munit_assert_int(array_list_set_i32(NULL, 0, 1), ==, RC_NOT_INITIALIZED);
    munit_assert_int32(array_list_get_i32(NULL, 0), ==, 0);
    munit_assert_false(array_list_get_bool(NULL, 0));
    munit_assert_null(array_list_get_ptr(NULL, 0));
    munit_assert_null(array_list_get_element(NULL, 0));
    return MUNIT_OK;
}

/* Input validation, bounds checks and element-size guards. */
static MunitResult test_array_list_errors(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    munit_assert_int(array_list_variant_init(impl, "i32")(NULL, 1), ==, RC_BAD_INPUT_ARG);

    array_list_t bad = (array_list_t)0x1;
    munit_assert_int(array_list_variant_init(impl, "i32")(&bad, -1), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);
    munit_assert_int(array_list_init_generic(impl, &bad, 1, 0), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);
    munit_assert_int(array_list_init_generic(impl, &bad, INT32_MAX, SIZE_MAX / 2), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);

    array_list_u8_t list = NULL;
    munit_assert_int(array_list_variant_init(impl, "u8")(&list, 2), ==, RC_OK);

    munit_assert_int(array_list_set_u8(list, -1, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int(array_list_set_u8(list, 2, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_uint8(array_list_get_u8(list, 2), ==, 0);
    munit_assert_null(array_list_get_element(list, -1));
    munit_assert_int(array_list_resize(list, -1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int32(array_list_get_length(list), ==, 2);

    /* A value wider than the element is refused, including on append, which
     * must leave the length untouched. */
    munit_assert_int(array_list_set_i32(list, 0, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int32(array_list_get_i32(list, 0), ==, 0);
    munit_assert_int(array_list_append_i32(list, 1), ==, RC_BAD_INPUT_ARG);
    munit_assert_int32(array_list_get_length(list), ==, 2);

    array_list_free(list);
    return MUNIT_OK;
}

/* Create a copy on the named implementation. */
static rc_t array_list_init_copy_on(const char *impl, array_list_t *out, array_list_view_t source)
{
    if (strcmp(impl, "standard") == 0)
        return array_list_init_copy(out, source);
    return array_list_init_greedy_copy(out, source);
}

/* A copy matches its source and is independent of it, in both directions and
 * across implementations. */
static MunitResult test_array_list_copy(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    typedef struct
    {
        i32 id;
        f64 weight;
    } item_t;

    array_list_t source = NULL;
    munit_assert_int(array_list_init_generic(impl, &source, 0, sizeof(item_t)), ==, RC_OK);
    for (i32 i = 0; i < 5; i++)
    {
        item_t item = {.id = i, .weight = i * 0.5};
        munit_assert_int(array_list_append(source, &item), ==, RC_OK);
    }

    /* Copy onto both implementations whatever the source is. */
    const char *targets[] = {"standard", "greedy"};
    for (size_t t = 0; t < sizeof(targets) / sizeof(targets[0]); t++)
    {
        array_list_t copy = NULL;
        munit_assert_int(array_list_init_copy_on(targets[t], &copy, array_list_as_view(source)), ==, RC_OK);
        munit_assert_not_null(copy);
        munit_assert_int32(array_list_get_length(copy), ==, 5);
        munit_assert_size(array_list_get_element_size(copy), ==, sizeof(item_t));
        for (i32 i = 0; i < 5; i++)
        {
            const item_t *copied = (const item_t *)array_list_get_element(copy, i);
            munit_assert_int32(copied->id, ==, i);
            munit_assert_double(copied->weight, ==, i * 0.5);
        }

        ((item_t *)array_list_get_element(copy, 0))->id = 100;
        munit_assert_int(array_list_append(copy, NULL), ==, RC_OK);
        munit_assert_int32(((item_t *)array_list_get_element(source, 0))->id, ==, 0);
        munit_assert_int32(array_list_get_length(source), ==, 5);

        ((item_t *)array_list_get_element(source, 1))->id = -1;
        munit_assert_int32(((item_t *)array_list_get_element(copy, 1))->id, ==, 1);
        ((item_t *)array_list_get_element(source, 1))->id = 1;

        array_list_free(copy);
    }

    /* Copying an empty list yields an empty list that still works. */
    munit_assert_int(array_list_clear(source), ==, RC_OK);
    array_list_t empty_copy = NULL;
    munit_assert_int(array_list_init_copy_on(impl, &empty_copy, array_list_as_view(source)), ==, RC_OK);
    munit_assert_int32(array_list_get_length(empty_copy), ==, 0);
    munit_assert_size(array_list_get_element_size(empty_copy), ==, sizeof(item_t));
    munit_assert_int(array_list_append(empty_copy, NULL), ==, RC_OK);
    munit_assert_int32(array_list_get_length(empty_copy), ==, 1);
    array_list_free(empty_copy);
    array_list_free(source);

    munit_assert_int(array_list_init_copy_on(impl, NULL, array_list_as_view(NULL)), ==, RC_BAD_INPUT_ARG);
    array_list_t bad = (array_list_t)0x1;
    munit_assert_int(array_list_init_copy_on(impl, &bad, array_list_as_view(NULL)), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);
    return MUNIT_OK;
}

/* The generic copy keeps the source's implementation, which shows in how
 * each kind handles capacity: only a greedy copy keeps the old elements
 * reachable through a pointer taken before a small append. Beyond that, the
 * copy must match its source and be independent of it. */
static MunitResult test_array_list_generic_copy(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    array_list_u32_t source = NULL;
    munit_assert_int(array_list_variant_init(impl, "u32")(&source, 0), ==, RC_OK);
    for (u32 i = 0; i < 6; i++)
        munit_assert_int(array_list_append_u32(source, i * 3), ==, RC_OK);

    array_list_u32_t copy = NULL;
    munit_assert_int(array_list_copy(&copy, source), ==, RC_OK);
    munit_assert_not_null(copy);
    munit_assert_ptr_not_equal(copy, source);
    munit_assert_int32(array_list_get_length(copy), ==, 6);
    munit_assert_size(array_list_get_element_size(copy), ==, sizeof(u32));
    for (i32 i = 0; i < 6; i++)
        munit_assert_uint32(array_list_get_u32(copy, i), ==, (u32)i * 3);

    munit_assert_int(array_list_set_u32(copy, 0, 99), ==, RC_OK);
    munit_assert_uint32(array_list_get_u32(source, 0), ==, 0);

    /* A copy of a copy, made through a read-only view, still works. */
    array_list_view_u32_t view = array_list_as_view(copy);
    array_list_u32_t second = NULL;
    munit_assert_int(array_list_copy_from_view(&second, view), ==, RC_OK);
    munit_assert_uint32(array_list_get_u32(second, 0), ==, 99);

    /* Shrinking then regrowing by one fits in the retained capacity only for a
     * greedy list, so the store moves only for a standard one. This confirms
     * the copy has the source's resize behavior. */
    munit_assert_int(array_list_resize(second, 5), ==, RC_OK);
    const void *before = array_list_get_element(second, 0);
    munit_assert_int(array_list_append_u32(second, 7), ==, RC_OK);
    const void *after = array_list_get_element(second, 0);
    if (strcmp(impl, "greedy") == 0)
        munit_assert_ptr_equal(before, after);
    munit_assert_uint32(array_list_get_u32(second, 5), ==, 7);

    array_list_free(second);
    array_list_free(copy);
    array_list_free(source);

    munit_assert_int(array_list_copy(NULL, NULL), ==, RC_BAD_INPUT_ARG);
    array_list_t bad = (array_list_t)0x1;
    munit_assert_int(array_list_copy(&bad, NULL), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);
    munit_assert_int(array_list_copy_from_view(NULL, array_list_as_view(NULL)), ==, RC_BAD_INPUT_ARG);
    bad = (array_list_t)0x1;
    munit_assert_int(array_list_copy_from_view(&bad, array_list_as_view(NULL)), ==, RC_BAD_INPUT_ARG);
    munit_assert_null(bad);
    return MUNIT_OK;
}

/* Returns a view so the caller can read the list but not change it. */
static array_list_view_t array_list_view_test_expose(array_list_t list)
{
    return array_list_as_view(list);
}

/* A view reads the same values as its list, tracks later changes to it, and
 * answers safely for a NULL list. */
static MunitResult test_array_list_view(const MunitParameter params[], void *user_data)
{
    (void)user_data;
    const char *impl = munit_parameters_get(params, "impl");

    array_list_i32_t list = NULL;
    munit_assert_int(array_list_variant_init(impl, "i32")(&list, 0), ==, RC_OK);
    munit_assert_int(array_list_append_i32(list, 7), ==, RC_OK);
    munit_assert_int(array_list_append_i32(list, -3), ==, RC_OK);

    array_list_view_i32_t view = array_list_view_test_expose(list);
    munit_assert_int32(array_list_view_get_length(view), ==, 2);
    munit_assert_size(array_list_view_get_element_size(view), ==, sizeof(i32));
    munit_assert_int32(array_list_view_get_i32(view, 0), ==, 7);
    munit_assert_int32(array_list_view_get_i32(view, 1), ==, -3);
    munit_assert_int32(array_list_view_get_i32(view, 2), ==, 0);
    munit_assert_int64(array_list_view_get_i64(view, 0), ==, 0);
    munit_assert_int32(*(const i32 *)array_list_view_get_element(view, 1), ==, -3);
    munit_assert_null(array_list_view_get_element(view, 2));

    /* The view is not a snapshot: it sees writes made through the list. */
    munit_assert_int(array_list_append_i32(list, 11), ==, RC_OK);
    munit_assert_int(array_list_set_i32(list, 0, 8), ==, RC_OK);
    munit_assert_int32(array_list_view_get_length(view), ==, 3);
    munit_assert_int32(array_list_view_get_i32(view, 0), ==, 8);
    munit_assert_int32(array_list_view_get_i32(view, 2), ==, 11);

    array_list_free(list);

    array_list_view_t null_view = array_list_as_view(NULL);
    munit_assert_int32(array_list_view_get_length(null_view), ==, 0);
    munit_assert_size(array_list_view_get_element_size(null_view), ==, 0);
    munit_assert_null(array_list_view_get_element(null_view, 0));
    munit_assert_int32(array_list_view_get_i32(null_view, 0), ==, 0);
    munit_assert_false(array_list_view_get_bool(null_view, 0));
    munit_assert_null(array_list_view_get_ptr(null_view, 0));
    return MUNIT_OK;
}

static MunitTest test_suite_tests[] = {
    {(char *)"/ipv4/octets",     test_ipv4_octets,     NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL       },
    {(char *)"/ipv4/to-string",  test_ipv4_to_string,  NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL       },
    {(char *)"/ipv4/from-string", test_ipv4_from_string, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL      },
    {(char *)"/create",          test_create,          NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/dimensions/null", test_dimensions_null, NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/int32",   test_get_set_int32,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/8bit",    test_get_set_8bit,    NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/16bit",   test_get_set_16bit,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/32bit",   test_get_set_32bit,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/64bit",   test_get_set_64bit,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/bool",    test_get_set_bool,    NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-set/ptr",     test_get_set_ptr,     NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/get-cell/struct", test_get_cell_struct, NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/init/variants",   test_init_variants,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/resize",          test_resize,          NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/free/null",       test_free_null,       NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/null-safety",     test_null_safety,     NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/errors",          test_errors,          NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/create",        test_array_list_create,         NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/append-get-set", test_array_list_append_get_set, NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/struct",        test_array_list_struct,         NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/resize-clear",  test_array_list_resize_clear,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/null-safety",   test_array_list_null_safety,    NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL       },
    {(char *)"/array-list/copy",          test_array_list_copy,           NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/generic-copy",  test_array_list_generic_copy,   NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/view",          test_array_list_view,           NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {(char *)"/array-list/errors",        test_array_list_errors,         NULL, NULL, MUNIT_TEST_OPTION_NONE, test_params},
    {NULL,                       NULL,                 NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL       }
};

static const MunitSuite test_suite = {(char *)"crox", test_suite_tests, NULL, 1, MUNIT_SUITE_OPTION_NONE};

int main(int argc, char *argv[MUNIT_ARRAY_PARAM(argc + 1)])
{
    return munit_suite_main(&test_suite, NULL, argc, argv);
}
