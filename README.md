# int_set — библиотека множеств целых чисел

Компактная реализация множества неотрицательных целых чисел на битовом массиве (`uint64_t[]`).  
Наличие элемента кодируется битом **1**, отсутствие — битом **0**.

## Сборка

```bash
make          # собрать libintset.so и демо-приложение
make test     # запустить C-тесты
make py-test  # запустить Python-тесты через ctypes
make analyze  # статический анализ (cppcheck), отчёт → reports/
make sanitize # тесты с AddressSanitizer + UBSanitizer
make docs     # сгенерировать Doxygen HTML → docs/html/
make clean    # удалить артефакты сборки
```

## Быстрый старт (C)

```c
#include "int_set.h"

int_set_t *a, *b, *r;
int_set_create(100, &a);
int_set_add(a, 42);

int found;
int_set_contains(a, 42, &found);   // found == 1

int_set_create(100, &b);
int_set_add(b, 42); int_set_add(b, 7);
int_set_union(a, b, &r);           // r = {7, 42}

int_set_destroy(a);
int_set_destroy(b);
int_set_destroy(r);
```

## Быстрый старт (Python)

```python
import ctypes, os
lib = ctypes.CDLL("./libintset.so")
# ... см. python/test_int_set.py для полного примера
```

## Структура проекта

```
intset/
├── include/int_set.h   # публичный API с комментариями Doxygen
├── src/int_set.c       # реализация
├── demo/main.c         # демонстрационная программа
├── tests/test_int_set.c
├── python/test_int_set.py
├── Makefile
├── Doxyfile
└── .gitignore
```
# intset
