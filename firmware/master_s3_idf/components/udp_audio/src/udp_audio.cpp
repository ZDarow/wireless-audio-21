// udp_audio.cpp — реализация UDP аудио приёма.
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#include "udp_audio.h"
#include "esp_log.h"
#include "mbedtls/md.h"
#include <sys/time.h>

namespace audio21 {

static const char *TAG = "udp_audio";

UdpAudio::~UdpAudio()
{
    deinit();
}

esp_err_t UdpAudio::init(uint16_t port, const char* authKey)
{
    if (m_sock >= 0) {
        ESP_LOGW(TAG, "UDP audio already initialized");
        return ESP_OK;
    }

    m_port = port;
    m_authEnabled = (authKey != nullptr && authKey[0] != '\0');
    if (m_authEnabled && authKey) {
        strncpy(m_authKey, authKey, sizeof(m_authKey) - 1);
        m_authKey[sizeof(m_authKey) - 1] = '\0';
    }

    m_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (m_sock < 0) {
        ESP_LOGE(TAG, "failed to create socket: errno %d", errno);
        return ESP_ERR_NO_MEM;
    }

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(m_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        ESP_LOGE(TAG, "failed to bind socket to port %u: errno %d", port, errno);
        close(m_sock);
        m_sock = -1;
        return ESP_ERR_INVALID_STATE;
    }

    // Установим таймаут приёма по умолчанию
    struct timeval tv = { .tv_sec = 0, .tv_usec = 100000 }; // 100 мс
    setsockopt(m_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    ESP_LOGI(TAG, "UDP audio listener on port %u (auth=%d)", port, m_authEnabled ? 1 : 0);
    return ESP_OK;
}

esp_err_t UdpAudio::deinit()
{
    if (m_sock >= 0) {
        close(m_sock);
        m_sock = -1;
    }
    return ESP_OK;
}

bool UdpAudio::verifyHmac(const uint8_t* data, size_t len, const uint8_t* hmac)
{
    if (!m_authEnabled || m_authKey[0] == '\0') {
        return true; // аутентификация не включена
    }

    // mbedtls 4.x HMAC API. Сравниваем только первые kUdpAuthHmacSize = 8 байт
    // (требуется udp_audio_packet.hpp).
    unsigned char computed[32];
    size_t hmacLen = 8; // kUdpAuthHmacSize

    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1); // hmac=1
    mbedtls_md_hmac_starts(&ctx, (const uint8_t*)m_authKey, strlen(m_authKey));
    mbedtls_md_update(&ctx, data, len);
    mbedtls_md_hmac_finish(&ctx, computed);
    mbedtls_md_free(&ctx);

    // Постоянное время сравнения первых 8 байт
    int diff = 0;
    for (size_t i = 0; i < hmacLen; i++) {
        diff |= computed[i] ^ hmac[i];
    }
    return diff == 0;
}

esp_err_t UdpAudio::receive(uint32_t timeoutMs, UdpAudioRxCallback* cb)
{
    if (m_sock < 0) {
        return ESP_ERR_INVALID_STATE;
    }

    // Установим таймаут для этого вызова
    struct timeval tv = { .tv_sec = (time_t)(timeoutMs / 1000), .tv_usec = (suseconds_t)((timeoutMs % 1000) * 1000) };
    setsockopt(m_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct sockaddr_in srcAddr = {};
    socklen_t srcAddrLen = sizeof(srcAddr);

    ssize_t n = recvfrom(m_sock, m_rxBuffer, sizeof(m_rxBuffer), 0,
                         (struct sockaddr*)&srcAddr, &srcAddrLen);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
            return ESP_ERR_TIMEOUT; // таймаут — не ошибка
        }
        ESP_LOGE(TAG, "recvfrom failed: errno %d", errno);
        return ESP_ERR_INVALID_STATE;
    }

    m_packetsRxCount++;

    if (n < (ssize_t)sizeof(UdpAudioHeader)) {
        ESP_LOGW(TAG, "packet too small: %d bytes", n);
        return ESP_ERR_INVALID_SIZE;
    }

    UdpAudioHeader* hdr = reinterpret_cast<UdpAudioHeader*>(m_rxBuffer);

    // Определяем размер payload в зависимости от типа пакета.
    // Структура пакета: [header(8)][payload(N)][hmac(8)] для kMagicAuth,
    //                   [header(8)][payload(N)] для kMagicUnauth.
    size_t payloadLen;
    const uint8_t* receivedHmac = nullptr;

    if (hdr->magic == kMagicAuth) {
        if (n < (ssize_t)(sizeof(UdpAudioHeader) + 8)) {
            ESP_LOGW(TAG, "auth packet too small: %d bytes", n);
            m_authFailCount++;
            return ESP_ERR_INVALID_SIZE;
        }
        payloadLen = n - sizeof(UdpAudioHeader) - 8; // вычитаем HMAC в конце
        receivedHmac = m_rxBuffer + sizeof(UdpAudioHeader) + payloadLen;
    } else if (hdr->magic == kMagicUnauth) {
        payloadLen = n - sizeof(UdpAudioHeader);
    } else {
        ESP_LOGW(TAG, "unknown magic: 0x%04x", hdr->magic);
        return ESP_ERR_INVALID_STATE;
    }

    // Проверка аутентификации
    bool authOk = false;
    if (hdr->magic == kMagicAuth) {
        if (payloadLen == 0) {
            ESP_LOGW(TAG, "auth packet has no payload: %zu bytes", payloadLen);
            m_authFailCount++;
            return ESP_ERR_INVALID_SIZE;
        }
        // HMAC считается над: header(8) + payload(payloadLen)
        if (payloadLen > 1200) {
            ESP_LOGW(TAG, "payload too large for HMAC buffer: %zu bytes", payloadLen);
            m_authFailCount++;
            return ESP_ERR_INVALID_SIZE;
        }
        uint8_t hmacData[1208];  // 8 header bytes + max payload 1200
        size_t hmacDataLen = 0;
        memcpy(hmacData + hmacDataLen, m_rxBuffer, 8);           // magic + sequence + timestampSamples
        hmacDataLen += 8;
        memcpy(hmacData + hmacDataLen, m_rxBuffer + sizeof(UdpAudioHeader), payloadLen);  // payload
        hmacDataLen += payloadLen;
        authOk = verifyHmac(hmacData, hmacDataLen, receivedHmac);
        if (!authOk) {
            m_authFailCount++;
            ESP_LOGW(TAG, "HMAC verification failed");
            return ESP_ERR_INVALID_STATE;
        }
        m_authOkCount++;
    } else if (hdr->magic == kMagicUnauth) {
        if (m_authEnabled) {
            // Ключ настроен — не принимаем неаутентифицированные пакеты (V4)
            m_authFailCount++;
            return ESP_ERR_INVALID_STATE;
        }
        authOk = true;
    }

    // Payload должен быть чётным числом байт (стерео int16)
    if (payloadLen % 2 != 0) {
        ESP_LOGW(TAG, "payload odd size: %zu bytes", payloadLen);
        return ESP_ERR_INVALID_SIZE;
    }

    size_t nSamplesPerChannel = payloadLen / 2 / 2; // /2 для int16, /2 для стерео
    if (nSamplesPerChannel == 0 || cb == nullptr) {
        return ESP_OK;
    }

    const int16_t* pcm = reinterpret_cast<const int16_t*>(m_rxBuffer + sizeof(UdpAudioHeader));
    cb->onPcm(pcm, nSamplesPerChannel);

    return ESP_OK;
}

} // namespace audio21
