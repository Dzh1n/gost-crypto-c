#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "bbs.h"

#define BUFFER_SIZE 4096
#define MAX_PATH 4096

int get_number_of_sequences() {
    int sequence_count;
    printf("Number of sequences to generate:\n");
    while (scanf("%d", &sequence_count) != 1 || sequence_count < 1) {
        printf("Error: enter at least 1 sequence.\n");
        scanf("%*[^\n]");
    }
    return sequence_count;
}

uint64_t get_sequence_size() {
    unsigned long long sequence_size;
    printf("Enter the sequence size:\n");
    while (scanf("%llu", &sequence_size) != 1 || sequence_size < 1) {
        printf("Error: the sequence length must not be less than 1\n");
        scanf("%*[^\n]");
    }
    return (uint64_t)sequence_size;
}

int get_file_path(char* file_path) {
    printf("Enter the file path to save the sequences:\n");
    if (scanf("%4095s", file_path) != 1) {
        printf("Wrong file path\n");
        return 1;
    }
    return 0;
}

int main() {
    printf("Starting program...\n");
    int sequence_count = get_number_of_sequences();
    uint64_t sequence_size = get_sequence_size();

    char file_path[MAX_PATH];
    if (get_file_path(file_path)) {
        return 1;
    }

    FILE* output_file = fopen(file_path, "wb");
    if (output_file == NULL) {
        printf("Cannot open %s\n", file_path);
        return 1;
    }

    size_t bytes = (size_t)((sequence_size + 7) / 8);
    int last_bits = (int)(sequence_size % 8);
    size_t full_bytes = last_bits ? bytes - 1 : bytes;
    uint8_t buffer[BUFFER_SIZE];
    int attempts = 0;
    clock_t start_time = clock();

    for (int k = 0; k < sequence_count; k++) {
        uint32_t p = 0, q = 0;
        uint64_t seed = 0;
        int check_passed = 0;
        while (!check_passed) {
            if (bbs_prime(&p) || bbs_prime(&q) || bbs_seed(&seed, p, q)) {
                printf("Error: system RNG is unavailable\n");
                fclose(output_file);
                return 1;
            }
            attempts++;
            check_passed = (p != q) && !bbs_balance_check(p, q, seed, sequence_size);
        }

        bbs_ctx_t ctx;
        if (bbs_init(&ctx, p, q, seed)) {
            printf("Error: invalid BBS parameters\n");
            fclose(output_file);
            return 1;
        }

        fprintf(output_file, "Key%d:\n", k + 1);
        for (size_t offset = 0; offset < full_bytes; offset += sizeof(buffer)) {
            size_t chunk = (full_bytes - offset < sizeof(buffer)) ? full_bytes - offset : sizeof(buffer);
            bbs_bytes(&ctx, buffer, chunk);
            fwrite(buffer, 1, chunk, output_file);
        }
        if (last_bits) {
            uint8_t last = 0;
            for (int j = 0; j < last_bits; j++) {
                last = (uint8_t)((last << 1) ^ bbs_bit(&ctx));
            }
            last = (uint8_t)(last << (8 - last_bits));
            fwrite(&last, 1, 1, output_file);
        }
        fputc('\n', output_file);
    }

    fclose(output_file);
    clock_t end_time = clock();
    printf("Success. Running time: %llu ms, parameters selected in %d attempts.\n",
        (unsigned long long)((end_time - start_time) * 1000ULL / CLOCKS_PER_SEC), attempts);
    return 0;
}
