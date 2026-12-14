#ifndef KDF_H
#define KDF_H

#include <stdint.h>
#include <stddef.h>

/* Контекст параметров KDF (заменяет class kdf) */
typedef struct {
    uint8_t salt[32];
    int has_salt; // Флаг: 1 - соль задана вручную/сгенерирована, 0 - нужна генерация
    
    uint64_t L_val;       // Требуемая длина ключа в байтах
    uint8_t L_bytes[8];   // Длина, закодированная в байтах
    size_t L_len;         // Размерность (8 байт)
    
    // Константные указатели на контекст (избегаем лишнего выделения памяти)
    const uint8_t *P;     // Метка использования
    size_t P_len;
    
    const uint8_t *U;     // Данные о субъектах
    size_t U_len;
    
    const uint8_t *A;     // Дополнительная информация
    size_t A_len;
} kdf_ctx_t;

/**
 * Инициализация контекста (очистка параметров)
 */
void kdf_init(kdf_ctx_t *ctx);

/* Сеттеры для контекстных параметров (Р 1323565.1.022-2018) */
void kdf_set_L(kdf_ctx_t *ctx, uint64_t L_val);
void kdf_set_P(kdf_ctx_t *ctx, const uint8_t *P, size_t P_len);
void kdf_set_U(kdf_ctx_t *ctx, const uint8_t *U, size_t U_len);
void kdf_set_A(kdf_ctx_t *ctx, const uint8_t *A, size_t A_len);
void kdf_set_salt(kdf_ctx_t *ctx, const uint8_t *salt);

/**
 * Основная функция генерации производного ключа.
 * @param ctx Инициализированный контекст со всеми параметрами.
 * @param master_key Мастер-ключ (32 байта).
 * @param out_key Указатель на буфер для записи результата (размер должен быть равен ctx->L_val).
 * @return 1 при успехе, 0 при системной ошибке (например, сбой RNG).
 */
int kdf_generate(kdf_ctx_t *ctx, const uint8_t *master_key, uint8_t *out_key);

#endif // KDF_H