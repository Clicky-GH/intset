/**
 * @file main.c
 * @brief Демонстрационная программа для int_set.
 */

#include "int_set.h"
#include <stdio.h>
#include <stdlib.h>

static void print_set(const char *name, int_set_t *s, size_t cap)
{
    size_t buf[512];
    size_t written = 0;
    int_set_to_array(s, buf, 512, &written);
    printf("%s = {", name);
    for (size_t i = 0; i < written; i++)
        printf("%zu%s", buf[i], i + 1 < written ? ", " : "");
    printf("}  (|%s|=%zu)\n", name, written);
    (void)cap;
}

int main(void)
{
    int_set_t *a = NULL, *b = NULL, *r = NULL;

    int_set_create(20, &a);
    int_set_create(20, &b);

    /* A = {1,2,3,4,10}, B = {3,4,5,6,10} */
    size_t va[] = {1,2,3,4,10};
    size_t vb[] = {3,4,5,6,10};
    for (size_t i = 0; i < 5; i++) { int_set_add(a, va[i]); int_set_add(b, vb[i]); }

    print_set("A", a, 20);
    print_set("B", b, 20);
    puts("");

    int_set_union(a, b, &r);      print_set("A ∪ B", r, 20); int_set_destroy(r); r = NULL;
    int_set_intersect(a, b, &r);  print_set("A ∩ B", r, 20); int_set_destroy(r); r = NULL;
    int_set_diff(a, b, &r);       print_set("A \\ B", r, 20); int_set_destroy(r); r = NULL;
    int_set_diff(b, a, &r);       print_set("B \\ A", r, 20); int_set_destroy(r); r = NULL;
    int_set_sym_diff(a, b, &r);   print_set("A △ B", r, 20); int_set_destroy(r); r = NULL;
    puts("");

    /* Subset checks */
    int_set_t *sub = NULL;
    int_set_create(20, &sub);
    int_set_add(sub, 1); int_set_add(sub, 2);

    int result = 0;
    int_set_is_subset(sub, a, &result);
    printf("{1,2} ⊆ A : %s\n", result ? "true" : "false");
    int_set_is_proper_subset(sub, a, &result);
    printf("{1,2} ⊂ A : %s\n", result ? "true" : "false");
    int_set_is_proper_subset(a, a, &result);
    printf("A ⊂ A     : %s\n", result ? "true" : "false");

    int_set_destroy(sub);
    int_set_destroy(a);
    int_set_destroy(b);
    return 0;
}
