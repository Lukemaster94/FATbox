// FATbox-Simulator: Attrappe
#pragma once
#include "esp_now.h"
typedef int wifi_second_chan_t;
#define WIFI_SECOND_CHAN_NONE 0
#define WIFI_PS_NONE 0
inline esp_err_t esp_wifi_set_ps(int) { return ESP_OK; }
extern uint8_t g_simKanal;
inline esp_err_t esp_wifi_set_promiscuous(bool) { return ESP_OK; }
inline esp_err_t esp_wifi_set_channel(int ch, int) {
  g_simKanal = ch;
  return ESP_OK;
}
inline esp_err_t esp_wifi_get_channel(uint8_t* ch, wifi_second_chan_t* s) {
  *ch = g_simKanal;
  *s = 0;
  return ESP_OK;
}
