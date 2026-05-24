/**
 * @file test_int_set.c
 * @brief Unit-тесты для библиотеки int_set.
 *
 * Покрывают: типовые случаи, граничные значения, ошибочные аргументы.
 */

#include "int_set.h"
#include <stdio.h>
#include <stdlib.h>

/* ── Minimal test harness ─────────────────────────────────────────────────── */

static int g_passed = 0;
static int g_failed = 0;

#define ASSERT(cond, msg)                                               \
    do {                                                                \
        if (cond) {                                                     \
            printf("  PASS  %s\n", (msg));                             \
            g_passed++;                                                 \
        } else {                                                        \
            printf("  FAIL  %s  (line %d)\n", (msg), __LINE__);       \
            g_failed++;                                                 \
        }                                                               \
    } while (0)

/* ── Helpers ──────────────────────────────────────────────────────────────── */

static int_set_t *make(size_t cap)
{
    int_set_t *s = NULL;
    int rc = int_set_create(cap, &s);
    if (rc != INT_SET_OK) { printf("make(%zu) failed: %d\n", cap, rc); exit(1); }
    return s;
}

static void add_all(int_set_t *s, const size_t *vals, size_t n)
{
    for (size_t i = 0; i < n; i++) int_set_add(s, vals[i]);
}

/* ── Test groups ──────────────────────────────────────────────────────────── */

static void test_create_destroy(void)
{
    printf("\n[create/destroy]\n");

    int_set_t *s = NULL;
    ASSERT(int_set_create(0, &s)   == INT_SET_ERR_SIZE, "create cap=0 -> ERR_SIZE");
    ASSERT(int_set_create(10, NULL) == INT_SET_ERR_NULL, "create out=NULL -> ERR_NULL");

    ASSERT(int_set_create(1, &s)   == INT_SET_OK, "create cap=1 ok");
    int_set_destroy(s);

    ASSERT(int_set_create(128, &s) == INT_SET_OK, "create cap=128 ok");
    int_set_destroy(s);

    int_set_destroy(NULL); /* must not crash */
    ASSERT(1, "destroy(NULL) safe");
}

static void test_add_contains_remove(void)
{
    printf("\n[add/contains/remove]\n");
    int_set_t *s = make(64);
    int r = 0;

    ASSERT(int_set_add(NULL, 0)       == INT_SET_ERR_NULL,  "add NULL -> ERR_NULL");
    ASSERT(int_set_add(s, 64)         == INT_SET_ERR_RANGE, "add out-of-range -> ERR_RANGE");
    ASSERT(int_set_add(s, 63)         == INT_SET_OK,        "add boundary (63) ok");
    ASSERT(int_set_add(s, 0)          == INT_SET_OK,        "add 0 ok");

    ASSERT(int_set_contains(s, 63, &r) == INT_SET_OK && r == 1, "contains 63 -> 1");
    ASSERT(int_set_contains(s, 0,  &r) == INT_SET_OK && r == 1, "contains 0  -> 1");
    ASSERT(int_set_contains(s, 7,  &r) == INT_SET_OK && r == 0, "contains 7  -> 0");

    ASSERT(int_set_remove(s, 63)      == INT_SET_OK,        "remove 63 ok");
    ASSERT(int_set_contains(s, 63, &r) == INT_SET_OK && r == 0, "after remove: 63 -> 0");
    ASSERT(int_set_remove(s, 63)      == INT_SET_OK,        "remove absent is idempotent");

    ASSERT(int_set_contains(NULL, 0, &r) == INT_SET_ERR_NULL,  "contains NULL set -> ERR_NULL");
    ASSERT(int_set_contains(s, 0, NULL)  == INT_SET_ERR_NULL,  "contains NULL result -> ERR_NULL");
    ASSERT(int_set_contains(s, 64, &r)   == INT_SET_ERR_RANGE, "contains out-of-range -> ERR_RANGE");

    int_set_destroy(s);
}

static void test_cardinality(void)
{
    printf("\n[cardinality]\n");
    int_set_t *s = make(200);
    size_t c = 0;

    ASSERT(int_set_cardinality(s, &c) == INT_SET_OK && c == 0, "empty set cardinality = 0");

    size_t vals[] = {0, 1, 63, 64, 127, 128, 199};
    size_t n = sizeof(vals) / sizeof(vals[0]);
    add_all(s, vals, n);

    ASSERT(int_set_cardinality(s, &c) == INT_SET_OK && c == n,
           "cardinality after 7 inserts = 7");

    int_set_remove(s, 0);
    ASSERT(int_set_cardinality(s, &c) == INT_SET_OK && c == n - 1,
           "cardinality after remove = 6");

    ASSERT(int_set_cardinality(NULL, &c) == INT_SET_ERR_NULL, "cardinality NULL -> ERR_NULL");
    int_set_destroy(s);
}

static void test_set_operations(void)
{
    printf("\n[set operations]\n");
    int_set_t *a = make(10), *b = make(10), *r = NULL;
    size_t c = 0;
    int eq = 0;

    /* A = {1,2,3,4}  B = {3,4,5,6} */
    size_t va[] = {1,2,3,4}, vb[] = {3,4,5,6};
    add_all(a, va, 4);
    add_all(b, vb, 4);

    /* union */
    ASSERT(int_set_union(a, b, &r) == INT_SET_OK, "union ok");
    int_set_cardinality(r, &c);
    ASSERT(c == 6, "union cardinality = 6");
    int_set_destroy(r); r = NULL;

    /* intersect */
    ASSERT(int_set_intersect(a, b, &r) == INT_SET_OK, "intersect ok");
    int_set_cardinality(r, &c);
    ASSERT(c == 2, "intersect cardinality = 2");
    int_set_destroy(r); r = NULL;

    /* diff A\B */
    ASSERT(int_set_diff(a, b, &r) == INT_SET_OK, "diff ok");
    int_set_cardinality(r, &c);
    ASSERT(c == 2, "diff cardinality = 2");
    int_set_destroy(r); r = NULL;

    /* sym_diff */
    ASSERT(int_set_sym_diff(a, b, &r) == INT_SET_OK, "sym_diff ok");
    int_set_cardinality(r, &c);
    ASSERT(c == 4, "sym_diff cardinality = 4");
    int_set_destroy(r); r = NULL;

    /* incompatible sizes */
    int_set_t *big = make(20);
    ASSERT(int_set_union(a, big, &r) == INT_SET_ERR_COMPAT, "union incompat -> ERR_COMPAT");
    int_set_destroy(big);

    /* equals */
    int_set_t *a2 = NULL;
    int_set_copy(a, &a2);
    ASSERT(int_set_equals(a, a2, &eq) == INT_SET_OK && eq == 1, "copy equals original");
    int_set_add(a2, 9);
    ASSERT(int_set_equals(a, a2, &eq) == INT_SET_OK && eq == 0, "modified copy not equal");
    int_set_destroy(a2);

    int_set_destroy(a);
    int_set_destroy(b);
}

static void test_subsets(void)
{
    printf("\n[subset relations]\n");
    int_set_t *a = make(10), *b = make(10);
    int r = 0;

    /* A = {1,2}, B = {1,2,3} => A ⊂ B */
    size_t va[] = {1,2}, vb[] = {1,2,3};
    add_all(a, va, 2);
    add_all(b, vb, 3);

    ASSERT(int_set_is_subset(a, b, &r)        == INT_SET_OK && r == 1, "A⊆B true");
    ASSERT(int_set_is_proper_subset(a, b, &r) == INT_SET_OK && r == 1, "A⊂B true");
    ASSERT(int_set_is_subset(b, a, &r)        == INT_SET_OK && r == 0, "B⊆A false");
    ASSERT(int_set_is_proper_subset(b, a, &r) == INT_SET_OK && r == 0, "B⊂A false");

    /* equal sets */
    int_set_t *c = NULL;
    int_set_copy(a, &c);
    ASSERT(int_set_is_subset(a, c, &r)        == INT_SET_OK && r == 1, "A⊆A true");
    ASSERT(int_set_is_proper_subset(a, c, &r) == INT_SET_OK && r == 0, "A⊂A false");
    int_set_destroy(c);

    /* NULL checks */
    ASSERT(int_set_is_subset(NULL, b, &r)     == INT_SET_ERR_NULL,   "subset NULL a -> ERR_NULL");
    ASSERT(int_set_is_subset(a, NULL, &r)     == INT_SET_ERR_NULL,   "subset NULL b -> ERR_NULL");

    int_set_destroy(a);
    int_set_destroy(b);
}

static void test_to_array(void)
{
    printf("\n[to_array]\n");
    int_set_t *s = make(10);
    size_t buf[10]; size_t written = 0;

    size_t vals[] = {0, 5, 9};
    add_all(s, vals, 3);

    ASSERT(int_set_to_array(s, NULL, 0, &written) == INT_SET_OK && written == 3,
           "to_array NULL buf returns count=3");
    ASSERT(int_set_to_array(s, buf, 10, &written) == INT_SET_OK && written == 3,
           "to_array writes 3 elements");
    ASSERT(buf[0]==0 && buf[1]==5 && buf[2]==9, "to_array values correct {0,5,9}");

    ASSERT(int_set_to_array(NULL, buf, 10, &written) == INT_SET_ERR_NULL,
           "to_array NULL set -> ERR_NULL");
    ASSERT(int_set_to_array(s, buf, 10, NULL) == INT_SET_ERR_NULL,
           "to_array NULL written -> ERR_NULL");

    int_set_destroy(s);
}

static void test_large(void)
{
    printf("\n[large set — 10000 elements]\n");
    int_set_t *s = make(10000);
    for (size_t i = 0; i < 10000; i++) int_set_add(s, i);

    size_t c = 0;
    int_set_cardinality(s, &c);
    ASSERT(c == 10000, "large: cardinality 10000");

    for (size_t i = 0; i < 10000; i += 2) int_set_remove(s, i);
    int_set_cardinality(s, &c);
    ASSERT(c == 5000, "large: after removing evens, cardinality 5000");

    int_set_destroy(s);
}

/* ── Entry point ──────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== int_set test suite ===\n");

    test_create_destroy();
    test_add_contains_remove();
    test_cardinality();
    test_set_operations();
    test_subsets();
    test_to_array();
    test_large();

    printf("\n=== Results: %d passed, %d failed ===\n", g_passed, g_failed);
    return g_failed > 0 ? 1 : 0;
}
