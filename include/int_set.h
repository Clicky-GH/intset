/**
 * @file int_set.h
 * @brief Библиотека для работы с множествами целых чисел на битовой структуре.
 *
 * Реализует компактное представление множества неотрицательных целых чисел
 * в диапазоне [0, capacity-1] с помощью битового массива. Наличие элемента
 * кодируется битом 1, отсутствие — битом 0.
 *
 * Правила владения памятью:
 * - int_set_create() выделяет память; вызывающий обязан освободить её через int_set_destroy().
 * - Все операции (union, intersect, diff, sym_diff) возвращают новый объект,
 *   который также требует вызова int_set_destroy().
 */

#ifndef INT_SET_H
#define INT_SET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── Коды ошибок ─────────────────────────────────────────────────────────── */

/** @defgroup errors Коды ошибок
 *  @{
 */

/** Операция выполнена успешно. */
#define INT_SET_OK           0
/** Передан NULL-указатель. */
#define INT_SET_ERR_NULL    -1
/** Нулевая или недопустимая ёмкость. */
#define INT_SET_ERR_SIZE    -2
/** Значение элемента выходит за пределы [0, capacity-1]. */
#define INT_SET_ERR_RANGE   -3
/** Ошибка выделения памяти. */
#define INT_SET_ERR_ALLOC   -4
/** Несовместимые размерности операндов. */
#define INT_SET_ERR_COMPAT  -5

/** @} */

/* ── Основной тип ─────────────────────────────────────────────────────────── */

/**
 * @brief Непрозрачная структура множества целых чисел.
 *
 * Внутреннее представление скрыто; используйте только функции API.
 */
typedef struct int_set int_set_t;

/* ── Жизненный цикл ───────────────────────────────────────────────────────── */

/**
 * @brief Создаёт пустое множество заданной ёмкости.
 *
 * @param[in]  capacity  Максимальное значение элемента + 1 (> 0).
 * @param[out] out       Указатель, куда записывается адрес нового множества.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_SIZE, INT_SET_ERR_ALLOC.
 */
int int_set_create(size_t capacity, int_set_t **out);

/**
 * @brief Освобождает память, занятую множеством.
 *
 * Передача NULL безопасна (no-op).
 *
 * @param[in] s  Множество для уничтожения.
 */
void int_set_destroy(int_set_t *s);

/* ── Базовые операции ─────────────────────────────────────────────────────── */

/**
 * @brief Добавляет элемент в множество.
 *
 * @param[in,out] s      Множество.
 * @param[in]     value  Добавляемое значение (0 ≤ value < capacity).
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_RANGE.
 */
int int_set_add(int_set_t *s, size_t value);

/**
 * @brief Удаляет элемент из множества.
 *
 * Если элемент отсутствует — операция idempotent, возвращает INT_SET_OK.
 *
 * @param[in,out] s      Множество.
 * @param[in]     value  Удаляемое значение (0 ≤ value < capacity).
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_RANGE.
 */
int int_set_remove(int_set_t *s, size_t value);

/**
 * @brief Проверяет принадлежность элемента множеству.
 *
 * @param[in]  s      Множество.
 * @param[in]  value  Проверяемое значение.
 * @param[out] result Записывается 1 (входит) или 0 (не входит).
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_RANGE.
 */
int int_set_contains(const int_set_t *s, size_t value, int *result);

/**
 * @brief Возвращает мощность (число элементов) множества.
 *
 * @param[in]  s      Множество.
 * @param[out] count  Записывается число элементов.
 * @return INT_SET_OK, INT_SET_ERR_NULL.
 */
int int_set_cardinality(const int_set_t *s, size_t *count);

/**
 * @brief Возвращает ёмкость множества.
 *
 * @param[in]  s         Множество.
 * @param[out] capacity  Записывается ёмкость.
 * @return INT_SET_OK, INT_SET_ERR_NULL.
 */
int int_set_capacity(const int_set_t *s, size_t *capacity);

/* ── Операции над парами множеств ─────────────────────────────────────────── */

/**
 * @brief Вычисляет объединение двух множеств (A ∪ B).
 *
 * @param[in]  a    Первое множество.
 * @param[in]  b    Второе множество (должна совпадать ёмкость с a).
 * @param[out] out  Новое множество — результат.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT, INT_SET_ERR_ALLOC.
 */
int int_set_union(const int_set_t *a, const int_set_t *b, int_set_t **out);

/**
 * @brief Вычисляет пересечение двух множеств (A ∩ B).
 *
 * @param[in]  a    Первое множество.
 * @param[in]  b    Второе множество (должна совпадать ёмкость с a).
 * @param[out] out  Новое множество — результат.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT, INT_SET_ERR_ALLOC.
 */
int int_set_intersect(const int_set_t *a, const int_set_t *b, int_set_t **out);

/**
 * @brief Вычисляет разность множеств (A \ B).
 *
 * @param[in]  a    Уменьшаемое.
 * @param[in]  b    Вычитаемое (должна совпадать ёмкость с a).
 * @param[out] out  Новое множество — результат.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT, INT_SET_ERR_ALLOC.
 */
int int_set_diff(const int_set_t *a, const int_set_t *b, int_set_t **out);

/**
 * @brief Вычисляет симметрическую разность (A △ B).
 *
 * @param[in]  a    Первое множество.
 * @param[in]  b    Второе множество (должна совпадать ёмкость с a).
 * @param[out] out  Новое множество — результат.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT, INT_SET_ERR_ALLOC.
 */
int int_set_sym_diff(const int_set_t *a, const int_set_t *b, int_set_t **out);

/* ── Отношения включения ──────────────────────────────────────────────────── */

/**
 * @brief Проверяет нестрогое включение (A ⊆ B).
 *
 * @param[in]  a       Подмножество-кандидат.
 * @param[in]  b       Супермножество-кандидат.
 * @param[out] result  1 если A ⊆ B, иначе 0.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT.
 */
int int_set_is_subset(const int_set_t *a, const int_set_t *b, int *result);

/**
 * @brief Проверяет строгое включение (A ⊂ B, A ≠ B).
 *
 * @param[in]  a       Подмножество-кандидат.
 * @param[in]  b       Супермножество-кандидат.
 * @param[out] result  1 если A ⊂ B, иначе 0.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT.
 */
int int_set_is_proper_subset(const int_set_t *a, const int_set_t *b, int *result);

/* ── Вспомогательные ──────────────────────────────────────────────────────── */

/**
 * @brief Создаёт полную копию множества.
 *
 * @param[in]  s    Исходное множество.
 * @param[out] out  Новое множество — копия.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_ALLOC.
 */
int int_set_copy(const int_set_t *s, int_set_t **out);

/**
 * @brief Проверяет равенство двух множеств (A == B).
 *
 * @param[in]  a       Первое множество.
 * @param[in]  b       Второе множество.
 * @param[out] result  1 если равны, иначе 0.
 * @return INT_SET_OK, INT_SET_ERR_NULL, INT_SET_ERR_COMPAT.
 */
int int_set_equals(const int_set_t *a, const int_set_t *b, int *result);

/**
 * @brief Записывает элементы множества в массив.
 *
 * Если buf == NULL или buf_size == 0, только возвращает число элементов в *written.
 *
 * @param[in]  s         Множество.
 * @param[out] buf       Буфер для элементов (может быть NULL).
 * @param[in]  buf_size  Размер буфера.
 * @param[out] written   Число записанных элементов.
 * @return INT_SET_OK, INT_SET_ERR_NULL.
 */
int int_set_to_array(const int_set_t *s, size_t *buf, size_t buf_size, size_t *written);

#ifdef __cplusplus
}
#endif

#endif /* INT_SET_H */
