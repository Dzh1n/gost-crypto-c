#include "hmac.h"
#include "stribog.h"
#include <string.h>
#include <stdio.h>

void hmac_streebog256(const uint8_t* key, size_t key_len, const uint8_t* data, size_t data_len, uint8_t* mac) {
    uint8_t K[BLOCK_SIZE_STREEBOG] = {0};
    stribog_ctx_t ctx;
    
    if (key_len > BLOCK_SIZE_STREEBOG) {
        streebog_init(&ctx, HASH256);
        streebog_update(&ctx, key, key_len);
        streebog_final(&ctx, K);
    } else {
        memcpy(K, key, key_len);
    }

    uint8_t k_ipad[BLOCK_SIZE_STREEBOG];
    uint8_t k_opad[BLOCK_SIZE_STREEBOG];

    for (int i = 0; i < BLOCK_SIZE_STREEBOG; i++) {
        k_ipad[i] = K[i] ^ 0x36;
        k_opad[i] = K[i] ^ 0x5C;
    }

    uint8_t inner_hash[OUTPUT_SIZE_256];

    /* Внутреннее хеширование: скармливаем куски по очереди */
    streebog_init(&ctx, HASH256);
    streebog_update(&ctx, k_ipad, BLOCK_SIZE_STREEBOG);
    streebog_update(&ctx, data, data_len);
    streebog_final(&ctx, inner_hash);

    /* Внешнее хеширование */
    streebog_init(&ctx, HASH256);
    streebog_update(&ctx, k_opad, BLOCK_SIZE_STREEBOG);
    streebog_update(&ctx, inner_hash, OUTPUT_SIZE_256);
    streebog_final(&ctx, mac);
}

int hmac_test(void) {
    uint8_t key[32] = {
        0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
        0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f
    };
    uint8_t data[16] = {
        0x01,0x26,0xbd,0xb8,0x78,0x00,0xaf,0x21,0x43,0x41,0x45,0x65,0x63,0x78,0x01,0x00
    };
    uint8_t expected_res[32] = {
        0xa1,0xaa,0x5f,0x7d,0xe4,0x02,0xd7,0xb3,0xd3,0x23,0xf2,0x99,0x1c,0x8d,0x45,0x34,
        0x01,0x31,0x37,0x01,0x0a,0x83,0x75,0x4f,0xd0,0xaf,0x6d,0x7c,0xd4,0x92,0x2e,0xd9
    };
    
    uint8_t result[32];
    printf("Begin to test HMAC...\n");
    hmac_streebog256(key, 32, data, 16, result);
    
    for(int i = 0; i < 32; i++) {
        if(result[i] != expected_res[i]) {
            fprintf(stderr, "HMAC256 does not pass test at byte %d (expected %02x, got %02x)\n", i, expected_res[i], result[i]);
            return 0;
        }
    }
    printf("HMAC256 passed the test.\n");
    return 1;
}