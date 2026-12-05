// FATbox-Simulator: Attrappe
#pragma once
#include "esp_now.h"
#define WIFI_SECOND_CHAN_NONE 0
inline esp_err_t esp_wifi_set_promiscuous(bool) { return ESP_OK; }
inline esp_err_t esp_wifi_set_channel(int, int) { return ESP_OK; }
