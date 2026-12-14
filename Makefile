# Linux и Windows (MinGW, MSYS2)

CC      ?= gcc
CFLAGS  ?= -O2 -std=gnu11 -Wall -I . -I gost

LDLIBS :=
ifeq ($(OS),Windows_NT)
EXE := .exe
LDLIBS := -lbcrypt -lpsapi
endif

# Библиотека: хеш, HMAC, диверсификация ключа, системный ГСЧ
GOST_SRCS := gost/stribog.c gost/hmac.c gost/kdf.c gost/random.c

HEADERS := $(wildcard gost/*.h bbs/*.h)

PROGRAMS := bin/test_gost$(EXE) bin/kdf_bench$(EXE) bin/bbs_gen$(EXE)

all: $(PROGRAMS)

bin/kdf_bench$(EXE): kdf_bench/main.c $(GOST_SRCS) $(HEADERS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

bin/bbs_gen$(EXE): bbs/main.c bbs/bbs.c gost/random.c $(HEADERS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

bin/test_gost$(EXE): tests/test_gost.c bbs/bbs.c $(GOST_SRCS) $(HEADERS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

test: all
	./bin/test_gost

clean:
	rm -rf bin

.PHONY: all test clean
