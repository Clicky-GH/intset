"""
test_int_set.py — Python-тесты библиотеки int_set через ctypes.
Запуск: python3 tests/test_int_set.py
"""

import ctypes
import os
import sys

# ── Load library ──────────────────────────────────────────────────────────────

LIB_PATH = os.path.join(os.path.dirname(__file__), "..", "libintset.so")
lib = ctypes.CDLL(LIB_PATH)

# ── Error codes ───────────────────────────────────────────────────────────────

INT_SET_OK          =  0
INT_SET_ERR_NULL    = -1
INT_SET_ERR_SIZE    = -2
INT_SET_ERR_RANGE   = -3
INT_SET_ERR_ALLOC   = -4
INT_SET_ERR_COMPAT  = -5

# ── argtypes / restype declarations ──────────────────────────────────────────

c_size_t = ctypes.c_size_t
c_int    = ctypes.c_int
c_void_p = ctypes.c_void_p

# int_set_create(size_t capacity, int_set_t **out)
lib.int_set_create.argtypes = [c_size_t, ctypes.POINTER(c_void_p)]
lib.int_set_create.restype  = c_int

# int_set_destroy(int_set_t *s)
lib.int_set_destroy.argtypes = [c_void_p]
lib.int_set_destroy.restype  = None

# int_set_add(int_set_t *s, size_t value)
lib.int_set_add.argtypes = [c_void_p, c_size_t]
lib.int_set_add.restype  = c_int

# int_set_remove(int_set_t *s, size_t value)
lib.int_set_remove.argtypes = [c_void_p, c_size_t]
lib.int_set_remove.restype  = c_int

# int_set_contains(const int_set_t *s, size_t value, int *result)
lib.int_set_contains.argtypes = [c_void_p, c_size_t, ctypes.POINTER(c_int)]
lib.int_set_contains.restype  = c_int

# int_set_cardinality(const int_set_t *s, size_t *count)
lib.int_set_cardinality.argtypes = [c_void_p, ctypes.POINTER(c_size_t)]
lib.int_set_cardinality.restype  = c_int

# int_set_capacity(const int_set_t *s, size_t *capacity)
lib.int_set_capacity.argtypes = [c_void_p, ctypes.POINTER(c_size_t)]
lib.int_set_capacity.restype  = c_int

# binary operations
for _fn in ("int_set_union", "int_set_intersect", "int_set_diff", "int_set_sym_diff"):
    fn = getattr(lib, _fn)
    fn.argtypes = [c_void_p, c_void_p, ctypes.POINTER(c_void_p)]
    fn.restype  = c_int

# subset / equal
for _fn in ("int_set_is_subset", "int_set_is_proper_subset", "int_set_equals"):
    fn = getattr(lib, _fn)
    fn.argtypes = [c_void_p, c_void_p, ctypes.POINTER(c_int)]
    fn.restype  = c_int

# int_set_copy
lib.int_set_copy.argtypes = [c_void_p, ctypes.POINTER(c_void_p)]
lib.int_set_copy.restype  = c_int

# int_set_to_array
lib.int_set_to_array.argtypes = [c_void_p, ctypes.POINTER(c_size_t), c_size_t, ctypes.POINTER(c_size_t)]
lib.int_set_to_array.restype  = c_int

# ── Helpers ───────────────────────────────────────────────────────────────────

def make_set(cap, *values):
    ptr = c_void_p()
    assert lib.int_set_create(cap, ctypes.byref(ptr)) == INT_SET_OK
    for v in values:
        lib.int_set_add(ptr, v)
    return ptr

def cardinality(ptr):
    c = c_size_t()
    lib.int_set_cardinality(ptr, ctypes.byref(c))
    return c.value

def contains(ptr, v):
    r = c_int()
    lib.int_set_contains(ptr, v, ctypes.byref(r))
    return bool(r.value)

def to_set(ptr, cap):
    written = c_size_t()
    lib.int_set_to_array(ptr, None, 0, ctypes.byref(written))
    buf = (c_size_t * written.value)()
    lib.int_set_to_array(ptr, buf, written.value, ctypes.byref(written))
    return set(buf[:written.value])

# ── Test harness ──────────────────────────────────────────────────────────────

passed = 0
failed = 0

def check(cond, msg):
    global passed, failed
    if cond:
        print(f"  PASS  {msg}")
        passed += 1
    else:
        print(f"  FAIL  {msg}")
        failed += 1

# ── Tests ─────────────────────────────────────────────────────────────────────

print("\n[create / error codes]")
bad = c_void_p()
check(lib.int_set_create(0, ctypes.byref(bad)) == INT_SET_ERR_SIZE,
      "create(0) -> ERR_SIZE")
check(lib.int_set_create(10, None) == INT_SET_ERR_NULL,
      "create(10, NULL) -> ERR_NULL")

print("\n[add / contains / remove]")
s = make_set(100, 0, 50, 99)
check(contains(s, 0),  "contains 0  -> True")
check(contains(s, 50), "contains 50 -> True")
check(contains(s, 99), "contains 99 -> True")
check(not contains(s, 1), "contains 1  -> False")
lib.int_set_remove(s, 50)
check(not contains(s, 50), "after remove: contains 50 -> False")
r_int = c_int()
check(lib.int_set_add(s, 100) == INT_SET_ERR_RANGE, "add out-of-range -> ERR_RANGE")
lib.int_set_destroy(s)

print("\n[cardinality]")
s = make_set(10, 1, 2, 3, 4, 5)
check(cardinality(s) == 5, "cardinality {1..5} = 5")
lib.int_set_remove(s, 3)
check(cardinality(s) == 4, "after remove: cardinality = 4")
lib.int_set_destroy(s)

print("\n[set operations]")
a = make_set(10, 1, 2, 3, 4)
b = make_set(10, 3, 4, 5, 6)

res = c_void_p()
lib.int_set_union(a, b, ctypes.byref(res))
check(to_set(res, 10) == {1,2,3,4,5,6}, "union = {1,2,3,4,5,6}")
lib.int_set_destroy(res)

lib.int_set_intersect(a, b, ctypes.byref(res))
check(to_set(res, 10) == {3, 4}, "intersect = {3,4}")
lib.int_set_destroy(res)

lib.int_set_diff(a, b, ctypes.byref(res))
check(to_set(res, 10) == {1, 2}, "diff A\\B = {1,2}")
lib.int_set_destroy(res)

lib.int_set_sym_diff(a, b, ctypes.byref(res))
check(to_set(res, 10) == {1, 2, 5, 6}, "sym_diff = {1,2,5,6}")
lib.int_set_destroy(res)

# incompatible
big = make_set(20)
check(lib.int_set_union(a, big, ctypes.byref(res)) == INT_SET_ERR_COMPAT,
      "union incompat -> ERR_COMPAT")
lib.int_set_destroy(big)

lib.int_set_destroy(a)
lib.int_set_destroy(b)

print("\n[subset relations]")
a = make_set(10, 1, 2)
b = make_set(10, 1, 2, 3)
r = c_int()

lib.int_set_is_subset(a, b, ctypes.byref(r))
check(r.value == 1, "A⊆B true")
lib.int_set_is_proper_subset(a, b, ctypes.byref(r))
check(r.value == 1, "A⊂B true")
lib.int_set_is_subset(b, a, ctypes.byref(r))
check(r.value == 0, "B⊆A false")

# equal sets: subset but not proper
c_ptr = c_void_p()
lib.int_set_copy(a, ctypes.byref(c_ptr))
lib.int_set_is_proper_subset(a, c_ptr, ctypes.byref(r))
check(r.value == 0, "A⊂A (equal) false")
lib.int_set_destroy(c_ptr)

lib.int_set_destroy(a)
lib.int_set_destroy(b)

print("\n[large set]")
s = make_set(10000, *range(10000))
check(cardinality(s) == 10000, "large: cardinality 10000")
for i in range(0, 10000, 2):
    lib.int_set_remove(s, i)
check(cardinality(s) == 5000, "large: after remove evens, cardinality 5000")
lib.int_set_destroy(s)

# ── Summary ───────────────────────────────────────────────────────────────────

print(f"\n=== Results: {passed} passed, {failed} failed ===")
sys.exit(1 if failed else 0)
