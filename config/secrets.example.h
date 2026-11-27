// secrets.example.h — шаблон секретов для wireless-audio-21.
// Скопируйте в secrets_local.h и заполните реальными значениями,
// или задайте через build-флаги (-DWA_*=...), или через NVS при первом запуске.
// В этом файле все значения ПУСТЫЕ — не коммитьте реальные секреты!

#pragma once

#ifndef AUDIO_WIFI_SSID
#define AUDIO_WIFI_SSID ""
#endif

#ifndef AUDIO_WIFI_PASSWORD
#define AUDIO_WIFI_PASSWORD ""
#endif

#ifndef AUDIO_WIFI_AP_SSID
#define AUDIO_WIFI_AP_SSID ""
#endif

#ifndef AUDIO_WIFI_AP_PASSWORD
#define AUDIO_WIFI_AP_PASSWORD ""
#endif

#ifndef AUDIO_ESPNOW_PMK
#define AUDIO_ESPNOW_PMK ""
#endif

#ifndef AUDIO_ESPNOW_LMK
#define AUDIO_ESPNOW_LMK ""
#endif

#ifndef AUDIO_UDP_AUTH_KEY
#define AUDIO_UDP_AUTH_KEY ""
#endif

#ifndef AUDIO_OTA_PUBLIC_KEY
#define AUDIO_OTA_PUBLIC_KEY ""
#endif
