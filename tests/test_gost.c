#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "stribog.h"
#include "hmac.h"
#include "kdf.h"
#include "bbs/bbs.h"

static int pass = 0, fail = 0;

static void check(const char* name, int ok, const char* detail) {
    if (ok) {
        printf("PASS  %s\n", name);
        pass++;
    }
    else {
        printf("FAIL  %s  [%s]\n", name, detail);
        fail++;
    }
}

static void unhex(const char* s, uint8_t* out) {
    for (size_t i = 0; s[2 * i]; i++) {
        sscanf(s + 2 * i, "%2hhx", &out[i]);
    }
}

static void unhex_reversed(const char* s, uint8_t* out) {
    size_t len = strlen(s) / 2;
    unhex(s, out);
    for (size_t i = 0; i < len / 2; i++) {
        uint8_t tmp = out[i];
        out[i] = out[len - 1 - i];
        out[len - 1 - i] = tmp;
    }
}

static int same(const uint8_t* a, const uint8_t* b, size_t len) {
    return memcmp(a, b, len) == 0;
}

static void test_streebog_vector(const char* name, const char* message_hex,
                                 const char* h256_hex, const char* h512_hex) {
    // Контрольные примеры ГОСТ 34.11-2018
    uint8_t message[256], h256[32], h512[64], expected256[32], expected512[64];
    unhex_reversed(message_hex, message);
    unhex_reversed(h256_hex, expected256);
    unhex_reversed(h512_hex, expected512);
    size_t len = strlen(message_hex) / 2;

    stribog_ctx_t ctx;
    streebog_init(&ctx, HASH256);
    streebog_update(&ctx, message, len);
    streebog_final(&ctx, h256);
    check(name, same(h256, expected256, 32), "Стрибог-256");

    streebog_init(&ctx, HASH512);
    streebog_update(&ctx, message, len / 3);
    streebog_update(&ctx, message + len / 3, len - len / 3);
    streebog_final(&ctx, h512);
    check(name, same(h512, expected512, 64), "Стрибог-512");
}

static void test_hmac(void) {
    check("HMAC Стрибог-256: вектор из RFC 7836", hmac_test(), "");
}

static void test_kdf(void) {
    uint8_t master_key[32], salt[32], expected[64], result[64];
    for (int i = 0; i < 32; i++) {
        master_key[i] = (uint8_t)i;
        salt[i] = (uint8_t)(0x40 + i);
    }
    unhex("0ebc7a567bdf3b93a5d8a672310b1d8466f630a2bf2d38783553747a1ea04d27"
          "904bd4fee88a17587d683c183f29656ec549fc54219dfc7a7bc7a3e553e1561d", expected);

    kdf_ctx_t kdf;
    kdf_init(&kdf);
    kdf_set_L(&kdf, 64);
    kdf_set_P(&kdf, (const uint8_t*)"KDF_SELF_TEST", 13);
    kdf_set_salt(&kdf, salt);
    int generated = kdf_generate(&kdf, master_key, result);
    check("KDF (Р 1323565.1.022-2018): совпадает с независимым эталоном", generated && same(result, expected, 64), "");
}

static void test_bbs(void) {
    uint8_t expected[4], result[4];
    unhex("92bbcfbb", expected);

    bbs_ctx_t ctx;
    int ok = bbs_init(&ctx, 1000003, 1000039, 987654321) == 0;
    bbs_bytes(&ctx, result, 4);
    check("BBS: последовательность совпадает с независимым эталоном", ok && same(result, expected, 4), "");

    check("BBS: баланс нулей и единиц проходит критерий Пирсона (200000 бит)",
        bbs_balance_check(1000003, 1000039, 987654321, 200000) == 0, "");

    check("BBS: непростое число и нулевое состояние отклоняются",
        bbs_init(&ctx, 1000051, 1000039, 5) != 0 && bbs_init(&ctx, 1000003, 1000039, 0) != 0, "");
}

int main(void) {
    test_streebog_vector("Стрибог: контрольный пример 1 ГОСТ 34.11-2018",
        "323130393837363534333231303938373635343332313039383736353433323130393837363534333231303938373635343332313039383736353433323130",
        "00557be5e584fd52a449b16b0251d05d27f94ab76cbaa6da890b59d8ef1e159d",
        "486f64c1917879417fef082b3381a4e211c324f074654c38823a7b76f830ad00fa1fbae42b1285c0352f227524bc9ab16254288dd6863dccd5b9f54a1ad0541b");
    test_streebog_vector("Стрибог: контрольный пример 2 ГОСТ 34.11-2018",
        "fbe2e5f0eee3c820fbeafaebef20fffbf0e1e0f0f520e0ed20e8ece0ebe5f0f2f120fff0eeec20f120faf2fee5e2202ce8f6f3ede220e8e6eee1e8f0f2d1202ce8f0f2e5e220e5d1",
        "508f7e553c06501d749a66fc28c6cac0b005746d97537fa85d9e40904efed29d",
        "28fbc9bada033b1460642bdcddb90c3fb3e56c497ccd0f62b8a2ad4935e85f037613966de4ee00531ae60f3b5a47f8dae06915d5f2f194996fcabf2622e6881e");
    test_hmac();
    test_kdf();
    test_bbs();

    printf("RESULT pass=%d fail=%d\n", pass, fail);
    return fail == 0 ? 0 : 1;
}
