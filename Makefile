# Makefile — int_set library
# Usage:
#   make          — build shared library + demo
#   make test     — run C tests
#   make py-test  — run Python tests
#   make syntax   — clang-tidy static analysis (or cppcheck)
#   make analyze  — cppcheck deep analysis, saves to reports/
#   make sanitize — rebuild with ASan+UBSan and run C tests
#   make docs     — generate Doxygen HTML documentation
#   make clean    — remove build artefacts

CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -fPIC -Iinclude
LDFLAGS := -shared

SRC     := src/int_set.c
OBJ     := $(SRC:.c=.o)
LIB     := libintset.so

DEMO_SRC := demo/main.c
DEMO_BIN := demo_app

TEST_SRC := tests/test_int_set.c
TEST_BIN := tests/test_int_set

REPORTS  := reports

.PHONY: all test py-test syntax analyze sanitize docs clean

# ── Build ─────────────────────────────────────────────────────────────────────

all: $(LIB) $(DEMO_BIN)

$(LIB): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(DEMO_BIN): $(DEMO_SRC) $(LIB)
	$(CC) $(CFLAGS) -o $@ $< -L. -lintset -Wl,-rpath,.

# ── Tests ─────────────────────────────────────────────────────────────────────

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRC) $(LIB)
	$(CC) $(CFLAGS) -o $@ $< -L. -lintset -Wl,-rpath,.

py-test: $(LIB)
	python3 python/test_int_set.py

# ── Static analysis ───────────────────────────────────────────────────────────

syntax:
	@if command -v clang-tidy >/dev/null 2>&1; then \
	    clang-tidy $(SRC) -- $(CFLAGS); \
	else \
	    cppcheck --enable=all --suppress=missingIncludeSystem \
	             -Iinclude $(SRC); \
	fi

analyze: $(REPORTS)
	cppcheck --enable=all --suppress=missingIncludeSystem \
	         --xml --xml-version=2 -Iinclude $(SRC) 2>$(REPORTS)/cppcheck.xml || true
	cppcheck --enable=all --suppress=missingIncludeSystem \
	         -Iinclude $(SRC) 2>$(REPORTS)/cppcheck.txt || true
	@echo "Results saved to $(REPORTS)/"

$(REPORTS):
	mkdir -p $(REPORTS)

# ── Sanitizers ────────────────────────────────────────────────────────────────

sanitize:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -g \
	    -fno-omit-frame-pointer \
	    -shared -fPIC -o libintset_san.so $(SRC)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -g \
	    -fno-omit-frame-pointer \
	    -o tests/test_int_set_san $(TEST_SRC) \
	    -L. libintset_san.so -Wl,-rpath,.
	./tests/test_int_set_san
	rm -f libintset_san.so tests/test_int_set_san

# ── Documentation ─────────────────────────────────────────────────────────────

docs:
	doxygen Doxyfile

# ── Clean ─────────────────────────────────────────────────────────────────────

clean:
	rm -f $(OBJ) $(LIB) $(DEMO_BIN) $(TEST_BIN) \
	      libintset_san.so tests/test_int_set_san
	rm -rf docs/html docs/latex
