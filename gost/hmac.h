#ifndef HMAC_H
#define HMAC_H

#include <stdint.h>
#include <stddef.h>

/**
 * Вычисление HMAC на базе ГОСТ 34.11-2018 (Стрибог-256)
 * @param key Указатель на ключ
 * @param key_len Длина ключа в байтах
 * @param data Указатель на сообщение
 * @param data_len Длина сообщения в байтах
 * @param mac Указатель на буфер для итогового MAC (должен быть не менее 32 байт)
 */
void hmac_streebog256(const uint8_t* key, size_t key_len, const uint8_t* data, size_t data_len, uint8_t* mac);

/**
 * Функция для самотестирования алгоритма HMAC
 * @return 1 в случае успеха, 0 в случае ошибки
 */
int hmac_test(void);

#endif 