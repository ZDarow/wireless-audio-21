#ifndef OTA_UPDATE_H
#define OTA_UPDATE_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// Запустить OTA обновление по указанному URL.
// Блокирующий вызов: возвращает ESP_OK при успешном обновении,
// иначе код ошибки ESP-IDF.
// signatureHex — опциональная HMAC-SHA256 подпись образа (64 hex-символа).
// publicKeyHex — опциональный HMAC ключ для верификации подписи (hex).
// Если publicKey задан, подпись обязательна; при отсутствии/неверной подписи — отказ.
// После успешного обновления устройство перезагружается автоматически.
esp_err_t ota_update_start(const char *url, const char *signatureHex, const char *publicKeyHex);

#ifdef __cplusplus
}
#endif

#endif // OTA_UPDATE_H
