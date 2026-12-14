#include "kdf.h"
#include "hmac.h"
#include "random.h"
#include <string.h>

void kdf_init(kdf_ctx_t *ctx) {
    memset(ctx, 0, sizeof(kdf_ctx_t));
}

void kdf_set_L(kdf_ctx_t *ctx, uint64_t L_val) {
    ctx->L_val = L_val;
    ctx->L_len = 8;
    for (int i = 0; i < 8; i++) {
        ctx->L_bytes[i] = (uint8_t)((L_val >> (i * 8)) & 0xFF);
    }
}

void kdf_set_P(kdf_ctx_t *ctx, const uint8_t *P, size_t P_len) {
    ctx->P = P;
    ctx->P_len = P_len;
}

void kdf_set_U(kdf_ctx_t *ctx, const uint8_t *U, size_t U_len) {
    ctx->U = U;
    ctx->U_len = U_len;
}

void kdf_set_A(kdf_ctx_t *ctx, const uint8_t *A, size_t A_len) {
    ctx->A = A;
    ctx->A_len = A_len;
}

void kdf_set_salt(kdf_ctx_t *ctx, const uint8_t *salt) {
    memcpy(ctx->salt, salt, 32);
    ctx->has_salt = 1;
}

int kdf_generate(kdf_ctx_t *ctx, const uint8_t *master_key, uint8_t *out_key) {
    if (!ctx->has_salt) {
        if (random_bytes(ctx->salt, 32)) return 0;
        ctx->has_salt = 1;
    }

    uint8_t K1[32];
    for (int i = 0; i < 32; i++) {
        K1[i] = master_key[i] ^ ctx->salt[i];
    }

    uint8_t zi[32] = {0};
    uint64_t C = 1;
    size_t num_blocks = (ctx->L_val + 31) / 32;

    size_t format_len = 1 + 32 + 32 + ctx->L_len + ctx->P_len + ctx->U_len + ctx->A_len;
    
    // ОПТИМИЗАЦИЯ: Буфер на стеке вместо медленного malloc()
    uint8_t format_str[1024]; 
    if (format_len > sizeof(format_str)) return 0; 

    size_t offset_out = 0;

    for (size_t i = 0; i < num_blocks; i++, C++) {
        size_t pos = 0;
        format_str[pos++] = 0x00; 

        for (int j = 0; j < 32; j++) {
            if (j < 8) format_str[pos++] = (uint8_t)((C >> (j * 8)) & 0xFF);
            else format_str[pos++] = 0x00;
        }

        memcpy(&format_str[pos], zi, 32); pos += 32;

        if (ctx->L_len > 0) { memcpy(&format_str[pos], ctx->L_bytes, ctx->L_len); pos += ctx->L_len; }
        if (ctx->P_len > 0) { memcpy(&format_str[pos], ctx->P, ctx->P_len); pos += ctx->P_len; }
        if (ctx->U_len > 0) { memcpy(&format_str[pos], ctx->U, ctx->U_len); pos += ctx->U_len; }
        if (ctx->A_len > 0) { memcpy(&format_str[pos], ctx->A, ctx->A_len); pos += ctx->A_len; }

        hmac_streebog256(K1, 32, format_str, format_len, zi);

        size_t bytes_to_copy = 32;
        if (i == num_blocks - 1 && (ctx->L_val % 32 != 0)) {
            bytes_to_copy = ctx->L_val % 32;
        }
        memcpy(out_key + offset_out, zi, bytes_to_copy);
        offset_out += bytes_to_copy;
    }

    return 1;
}