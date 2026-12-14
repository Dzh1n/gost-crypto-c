#include "bbs.h"
#include "random.h"

static unsigned __int128 sqr_mod(unsigned __int128 x, unsigned __int128 n) {
    return (unsigned __int128)(((__uint128_t)x * (__uint128_t)x) % (__uint128_t)n);
}

static uint64_t gcd(uint64_t a, uint64_t b) {
    while (a != b) {
        if (a > b) {
            a -= b;
        }
        else {
            b -= a;
        }
    }
    return a;
}

static int is_prime_and_valid(uint32_t number) {
    if ((number % 4) != 3 || number < 1000000) {
        return 0;
    }
    for (uint32_t i = 3; (uint64_t)i * i <= number; i += 2) {
        if (number % i == 0) {
            return 0;
        }
    }
    return 1;
}

int bbs_init(bbs_ctx_t* ctx, uint32_t p, uint32_t q, uint64_t seed) {
    if (!is_prime_and_valid(p) || !is_prime_and_valid(q) || p == q) {
        return 1;
    }
    unsigned __int128 n = (unsigned __int128)p * (unsigned __int128)q;
    if (seed == 0 || seed >= n || gcd(seed, (uint64_t)n) != 1) {
        return 1;
    }
    ctx->modulus = n;
    ctx->state = (unsigned __int128)seed;
    return 0;
}

int bbs_prime(uint32_t* prime) {
    uint32_t candidate;
    do {
        if (random_bytes((uint8_t*)&candidate, sizeof(candidate))) {
            return 1;
        }
    } while (!is_prime_and_valid(candidate));
    *prime = candidate;
    return 0;
}

int bbs_seed(uint64_t* seed, uint32_t p, uint32_t q) {
    uint64_t n = (uint64_t)p * (uint64_t)q;
    uint64_t candidate;
    do {
        if (random_bytes((uint8_t*)&candidate, sizeof(candidate))) {
            return 1;
        }
        candidate %= n;
    } while (candidate == 0 || gcd(candidate, n) != 1);
    *seed = candidate;
    return 0;
}

int bbs_bit(bbs_ctx_t* ctx) {
    ctx->state = sqr_mod(ctx->state, ctx->modulus);
    return (int)(ctx->state & 1);
}

void bbs_bytes(bbs_ctx_t* ctx, uint8_t* out, size_t len) {
    for (size_t i = 0; i < len; i++) {
        uint8_t byte = 0;
        for (int j = 0; j < 8; j++) {
            byte = (uint8_t)((byte << 1) ^ bbs_bit(ctx));
        }
        out[i] = byte;
    }
}

int bbs_balance_check(uint32_t p, uint32_t q, uint64_t seed, uint64_t bits) {
    bbs_ctx_t ctx;
    if (bbs_init(&ctx, p, q, seed)) {
        return 1;
    }

    uint64_t ones_count = 0;
    for (uint64_t i = 0; i < bits; i++) {
        ones_count += (uint64_t)bbs_bit(&ctx);
    }

    long double deviation = (long double)ones_count - (long double)bits / 2;
    long double chi_squared = 2 * deviation * deviation / ((long double)bits / 2);
    return chi_squared > 2.71;
}
