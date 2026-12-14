#ifndef BBS_H
#define BBS_H

#include <stdint.h>
#include <stddef.h>

#if !defined(__SIZEOF_INT128__)
#error "Нужен компилятор с 128-битными целыми (GCC или Clang): в n = p * q не хватает 64 бит"
#endif

typedef struct {
    unsigned __int128 modulus;   // n = p * q
    unsigned __int128 state;     // текущее x
} bbs_ctx_t;

int bbs_init(bbs_ctx_t* ctx, uint32_t p, uint32_t q, uint64_t seed);

int bbs_prime(uint32_t* prime);

int bbs_seed(uint64_t* seed, uint32_t p, uint32_t q);

int bbs_balance_check(uint32_t p, uint32_t q, uint64_t seed, uint64_t bits);

int bbs_bit(bbs_ctx_t* ctx);

void bbs_bytes(bbs_ctx_t* ctx, uint8_t* out, size_t len);

#endif // BBS_H
