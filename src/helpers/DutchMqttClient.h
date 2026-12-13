#pragma once

#if defined(WITH_MQTT_OBSERVER) && defined(MQTT_OBSERVER_DUTCH)
#include <Arduino.h>
#include <mqtt_client.h>
#include <atomic>

// A small publishing-only adapter. ESP-IDF owns the WSS transport in its task;
// no DNS/TLS/connect wait runs in the radio loop. Reconnects use fresh tokens.
class DutchMqttClient {
  esp_mqtt_client_handle_t _client = nullptr;
  std::atomic<int> _state{-1};
  std::atomic<int> _tls_error{0};
  String _host;
  uint16_t _port = 443;
  uint16_t _buffer_size = 1536;
  uint32_t _started = 0;
  static void event(void *arg, esp_event_base_t base, int32_t id, void *data);
public:
  void setServer(const char *host, uint16_t port) { _host = host; _port = port; }
  void setBufferSize(uint16_t size) { _buffer_size = size; }
  bool connected() const { return _state.load() == 0; }
  bool connecting();
  int state() const { return _state.load(); }
  int tlsError() const { return _tls_error.load(); }
  bool connect(const char *id, const char *user, const char *password,
               const char *will_topic, uint8_t qos, bool retain, const char *will);
  void disconnect();
  bool publish(const char *topic, const char *payload, bool retain = false);
  void loop() {}
};
#endif
