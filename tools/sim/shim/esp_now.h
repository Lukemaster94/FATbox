// FATbox-Simulator: ESP-NOW-Attrappe. Gesendete Pakete landen in g_simSent,
// empfangene werden vom Testablauf über g_simRecvCb eingespeist.
#pragma once
#include "Arduino.h"

typedef int esp_err_t;
#define ESP_OK 0

typedef enum { WIFI_IF_STA = 0, WIFI_IF_AP = 1 } wifi_interface_t;

typedef struct {
  uint8_t peer_addr[6];
  uint8_t channel;
  wifi_interface_t ifidx;
  bool encrypt;
} esp_now_peer_info_t;

typedef void (*esp_now_recv_cb_t)(const uint8_t* mac, const uint8_t* data, int len);

extern esp_now_recv_cb_t g_simRecvCb;
extern std::vector<std::vector<uint8_t>> g_simSent;

inline esp_err_t esp_now_init() { return ESP_OK; }
inline esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t cb) {
  g_simRecvCb = cb;
  return ESP_OK;
}
inline esp_err_t esp_now_add_peer(const esp_now_peer_info_t*) { return ESP_OK; }
inline esp_err_t esp_now_send(const uint8_t*, const uint8_t* d, size_t n) {
  g_simSent.emplace_back(d, d + n);
  return ESP_OK;
}
