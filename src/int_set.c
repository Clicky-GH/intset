#include "int_set.h"

#include <stdlib.h>
#include <string.h>

/* ── Internal structure ───────────────────────────────────────────────────── */

struct int_set {
    size_t   capacity; /* number of representable values: [0, capacity-1] */
    size_t   nwords;   /* number of uint64_t words in bits[]               */
    uint64_t bits[];   /* flexible array — the actual bitset               */
};

/* ── Helpers ──────────────────────────────────────────────────────────────── */

static size_t words_needed(size_t capacity)
{
    return (capacity + 63u) / 64u;
}

/* popcount for a single word, portable fallback */
static size_t popcount64(uint64_t w)
{
#if defined(__GNUC__) || defined(__clang__)
    return (size_t)__builtin_popcountll((unsigned long long)w);
#else
    size_t c = 0;
    while (w) { c += (w & 1u); w >>= 1; }
    return c;
#endif
}

static int check_compat(const int_set_t *a, const int_set_t *b)
{
    if (!a || !b)              return INT_SET_ERR_NULL;
    if (a->capacity != b->capacity) return INT_SET_ERR_COMPAT;
    return INT_SET_OK;
}

/* Allocate a zeroed int_set with given capacity */
static int_set_t *alloc_set(size_t capacity)
{
    size_t nw  = words_needed(capacity);
    int_set_t *s = calloc(1, sizeof(int_set_t) + nw * sizeof(uint64_t));
    if (!s) return NULL;
    s->capacity = capacity;
    s->nwords   = nw;
    return s;
}

/* ── Lifecycle ────────────────────────────────────────────────────────────── */

int int_set_create(size_t capacity, int_set_t **out)
{
    if (!out)          return INT_SET_ERR_NULL;
    if (capacity == 0) return INT_SET_ERR_SIZE;

    int_set_t *s = alloc_set(capacity);
    if (!s) return INT_SET_ERR_ALLOC;

    *out = s;
    return INT_SET_OK;
}

void int_set_destroy(int_set_t *s)
{
    free(s); /* free(NULL) is safe */
}

/* ── Basic operations ─────────────────────────────────────────────────────── */

int int_set_add(int_set_t *s, size_t value)
{
    if (!s)               return INT_SET_ERR_NULL;
    if (value >= s->capacity) return INT_SET_ERR_RANGE;

    s->bits[value / 64u] |= (UINT64_C(1) << (value % 64u));
    return INT_SET_OK;
}

int int_set_remove(int_set_t *s, size_t value)
{
    if (!s)               return INT_SET_ERR_NULL;
    if (value >= s->capacity) return INT_SET_ERR_RANGE;

    s->bits[value / 64u] &= ~(UINT64_C(1) << (value % 64u));
    return INT_SET_OK;
}

int int_set_contains(const int_set_t *s, size_t value, int *result)
{
    if (!s || !result)    return INT_SET_ERR_NULL;
    if (value >= s->capacity) return INT_SET_ERR_RANGE;

    *result = ((s->bits[value / 64u] >> (value % 64u)) & UINT64_C(1)) ? 1 : 0;
    return INT_SET_OK;
}

int int_set_cardinality(const int_set_t *s, size_t *count)
{
    if (!s || !count) return INT_SET_ERR_NULL;

    size_t c = 0;
    for (size_t i = 0; i < s->nwords; i++)
        c += popcount64(s->bits[i]);
    *count = c;
    return INT_SET_OK;
}

int int_set_capacity(const int_set_t *s, size_t *capacity)
{
    if (!s || !capacity) return INT_SET_ERR_NULL;
    *capacity = s->capacity;
    return INT_SET_OK;
}

/* ── Set operations ───────────────────────────────────────────────────────── */

int int_set_union(const int_set_t *a, const int_set_t *b, int_set_t **out)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!out) return INT_SET_ERR_NULL;

    int_set_t *r = alloc_set(a->capacity);
    if (!r) return INT_SET_ERR_ALLOC;

    for (size_t i = 0; i < a->nwords; i++)
        r->bits[i] = a->bits[i] | b->bits[i];

    *out = r;
    return INT_SET_OK;
}

int int_set_intersect(const int_set_t *a, const int_set_t *b, int_set_t **out)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!out) return INT_SET_ERR_NULL;

    int_set_t *r = alloc_set(a->capacity);
    if (!r) return INT_SET_ERR_ALLOC;

    for (size_t i = 0; i < a->nwords; i++)
        r->bits[i] = a->bits[i] & b->bits[i];

    *out = r;
    return INT_SET_OK;
}

int int_set_diff(const int_set_t *a, const int_set_t *b, int_set_t **out)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!out) return INT_SET_ERR_NULL;

    int_set_t *r = alloc_set(a->capacity);
    if (!r) return INT_SET_ERR_ALLOC;

    for (size_t i = 0; i < a->nwords; i++)
        r->bits[i] = a->bits[i] & ~b->bits[i];

    *out = r;
    return INT_SET_OK;
}

int int_set_sym_diff(const int_set_t *a, const int_set_t *b, int_set_t **out)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!out) return INT_SET_ERR_NULL;

    int_set_t *r = alloc_set(a->capacity);
    if (!r) return INT_SET_ERR_ALLOC;

    for (size_t i = 0; i < a->nwords; i++)
        r->bits[i] = a->bits[i] ^ b->bits[i];

    *out = r;
    return INT_SET_OK;
}

/* ── Inclusion relations ──────────────────────────────────────────────────── */

int int_set_is_subset(const int_set_t *a, const int_set_t *b, int *result)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!result) return INT_SET_ERR_NULL;

    /* A ⊆ B  ⟺  (A & ~B) == 0  ⟺  every bit of A is also in B */
    for (size_t i = 0; i < a->nwords; i++) {
        if (a->bits[i] & ~b->bits[i]) { *result = 0; return INT_SET_OK; }
    }
    *result = 1;
    return INT_SET_OK;
}

int int_set_is_proper_subset(const int_set_t *a, const int_set_t *b, int *result)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!result) return INT_SET_ERR_NULL;

    int subset = 0, equal = 0;
    rc = int_set_is_subset(a, b, &subset);
    if (rc != INT_SET_OK) return rc;

    if (!subset) { *result = 0; return INT_SET_OK; }

    rc = int_set_equals(a, b, &equal);
    if (rc != INT_SET_OK) return rc;

    *result = !equal ? 1 : 0;
    return INT_SET_OK;
}

/* ── Utilities ────────────────────────────────────────────────────────────── */

int int_set_copy(const int_set_t *s, int_set_t **out)
{
    if (!s || !out) return INT_SET_ERR_NULL;

    int_set_t *r = alloc_set(s->capacity);
    if (!r) return INT_SET_ERR_ALLOC;

    memcpy(r->bits, s->bits, s->nwords * sizeof(uint64_t));
    *out = r;
    return INT_SET_OK;
}

int int_set_equals(const int_set_t *a, const int_set_t *b, int *result)
{
    int rc = check_compat(a, b);
    if (rc != INT_SET_OK) return rc;
    if (!result) return INT_SET_ERR_NULL;

    *result = memcmp(a->bits, b->bits, a->nwords * sizeof(uint64_t)) == 0 ? 1 : 0;
    return INT_SET_OK;
}

int int_set_to_array(const int_set_t *s, size_t *buf, size_t buf_size, size_t *written)
{
    if (!s || !written) return INT_SET_ERR_NULL;

    size_t cnt = 0;
    for (size_t v = 0; v < s->capacity; v++) {
        if ((s->bits[v / 64u] >> (v % 64u)) & UINT64_C(1)) {
            if (buf && cnt < buf_size)
                buf[cnt] = v;
            cnt++;
        }
    }
    *written = cnt;
    return INT_SET_OK;
}
