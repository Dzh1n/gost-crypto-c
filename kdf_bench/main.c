#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "hmac.h"
#include "kdf.h"

// Количество ключей для бенчмарка
#define DEFAULT_KEYS 1000000

#ifdef _WIN32
#define PSAPI_VERSION 1
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

static uint64_t now_ms() {
#ifdef _WIN32
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (uint64_t)(counter.QuadPart * 1000ULL / freq.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
#endif
}

static double get_cpu_time() {
    return (double)clock() / CLOCKS_PER_SEC;
}

static uint64_t get_ram_usage_kb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / 1024;
    }
    return 0;
#else
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return (uint64_t)usage.ru_maxrss;
    }
    return 0;
#endif
}

// Самопроверка KDF
static int kdf_self_test() {
    uint8_t master_key[32];
    uint8_t salt[32];
    for (int i = 0; i < 32; i++) {
        master_key[i] = (uint8_t)i;
        salt[i] = (uint8_t)(0x40 + i);
    }
    const uint8_t label[] = "KDF_SELF_TEST";
    uint8_t expected[64] = {
        0x0e,0xbc,0x7a,0x56,0x7b,0xdf,0x3b,0x93,0xa5,0xd8,0xa6,0x72,0x31,0x0b,0x1d,0x84,
        0x66,0xf6,0x30,0xa2,0xbf,0x2d,0x38,0x78,0x35,0x53,0x74,0x7a,0x1e,0xa0,0x4d,0x27,
        0x90,0x4b,0xd4,0xfe,0xe8,0x8a,0x17,0x58,0x7d,0x68,0x3c,0x18,0x3f,0x29,0x65,0x6e,
        0xc5,0x49,0xfc,0x54,0x21,0x9d,0xfc,0x7a,0x7b,0xc7,0xa3,0xe5,0x53,0xe1,0x56,0x1d
    };
    uint8_t result[64];

    printf("Begin to test KDF...\n");
    kdf_ctx_t kdf;
    kdf_init(&kdf);
    kdf_set_L(&kdf, 64);
    kdf_set_P(&kdf, label, strlen((char*)label));
    kdf_set_salt(&kdf, salt);
    if (!kdf_generate(&kdf, master_key, result)) {
        fprintf(stderr, "KDF failed: system RNG error\n");
        return 0;
    }
    if (memcmp(result, expected, 64) != 0) {
        fprintf(stderr, "KDF does not pass the test: derived key differs from the reference\n");
        return 0;
    }
    printf("KDF passed the test.\n");
    return 1;
}

int main(int argc, char* argv[]) {
    printf("--- Start Lab 2: KDF (GOST R 1323565.1.022-2018) ---\n\n");

    if (!hmac_test()) {
        fprintf(stderr, "FATAL ERROR: HMAC test failed. Aborting.\n");
        return -1;
    }
    printf("\n");

    if (!kdf_self_test()) {
        fprintf(stderr, "FATAL ERROR: KDF test failed. Aborting.\n");
        return -1;
    }
    printf("\n");

    uint64_t keys_to_generate = DEFAULT_KEYS;
    if (argc > 1) {
        char* end = NULL;
        keys_to_generate = strtoull(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || keys_to_generate == 0) {
            fprintf(stderr, "Usage: %s [number of keys to generate]\n", argv[0]);
            return -1;
        }
    }

    uint8_t master_key[32] = {
        0xff,0xee,0xdd,0xcc,0xbb,0xaa,0x99,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,0x00,
        0xf0,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa,0xfb,0xfc,0xfd,0xfe,0xff
    };

    kdf_ctx_t kdf;
    kdf_init(&kdf);
    kdf_set_L(&kdf, 64);
    const uint8_t P_label[] = "LAB2_KDF_TEST";
    kdf_set_P(&kdf, P_label, strlen((char*)P_label));

    uint8_t derived_key[64];

    printf("Starting benchmark: generating %llu derived keys...\n", (unsigned long long)keys_to_generate);

    // Запускаем таймеры стенда
    uint64_t start_wall = now_ms();
    double start_cpu = get_cpu_time();
    uint64_t max_ram_kb = 0;
    int failed = 0;

    for (uint64_t i = 1; i <= keys_to_generate && !failed; i++) {
        kdf.has_salt = 0;
        if (!kdf_generate(&kdf, master_key, derived_key)) {
            fprintf(stderr, "\nError generating key at iteration %llu\n", (unsigned long long)i);
            failed = 1;
        }

        // Индикация прогресса и сбор максимального ОЗУ (каждые 5000 итераций)
        if (i % 5000 == 0 || i == keys_to_generate) {
            uint64_t current_ram = get_ram_usage_kb();
            if (current_ram > max_ram_kb) max_ram_kb = current_ram;

            // Символ \r возвращает каретку в начало строки, создавая анимацию загрузки
            printf("\r[Progress] %llu / %llu keys | RAM Load: %llu KB",
                (unsigned long long)i, (unsigned long long)keys_to_generate, (unsigned long long)current_ram);
            fflush(stdout); // Принудительный вывод в консоль
        }
    }
    if (failed) {
        return -1;
    }
    printf("\n");

    double wall_time = (double)(now_ms() - start_wall) / 1000.0;
    double cpu_time = get_cpu_time() - start_cpu;
    double cpu_usage_percent = wall_time > 0 ? (cpu_time / wall_time) * 100.0 : 0.0;

    printf("\n--- Test Stand Results ---\n");
    printf("Total Wall Time : %.3f sec\n", wall_time);
    printf("Total CPU Time  : %.3f sec\n", cpu_time);
    printf("CPU Core Load   : %.1f %%\n", cpu_usage_percent);
    printf("Peak RAM Usage  : %llu KB (%.2f MB)\n", (unsigned long long)max_ram_kb, max_ram_kb / 1024.0);
    printf("Average Speed   : %.0f keys/sec\n", keys_to_generate / wall_time);

    printf("\nSample Derived Key (last generated):\n");
    for (int i = 0; i < 64; i++) {
        printf("%02x", derived_key[i]);
        if ((i + 1) % 32 == 0) printf("\n");
    }

    printf("\n--- End of Lab 2 ---\n");
    return 0;
}
