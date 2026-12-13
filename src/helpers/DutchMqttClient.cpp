#include "DutchMqttClient.h"

#if defined(WITH_MQTT_OBSERVER) && defined(MQTT_OBSERVER_DUTCH)
#include "DutchMqttRoots.h"

void DutchMqttClient::event(void *arg, esp_event_base_t, int32_t id, void *data) {
  auto *self = static_cast<DutchMqttClient *>(arg);
  auto *e = static_cast<esp_mqtt_event_handle_t>(data);
  if (id == MQTT_EVENT_CONNECTED) {
    self->_state = 0;
  } else if (id == MQTT_EVENT_ERROR) {
    auto *error = e->error_handle;
    self->_tls_error = error ? error->esp_tls_last_esp_err : 0;
    self->_state = error && error->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED
        ? (int)error->connect_return_code : -2;
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    // Preserve CONNACK/TLS errors for the status screen.
    int state = self->_state.load();
    if (state == 0 || state == -5) self->_state = -3;
  }
}

bool DutchMqttClient::connecting() {
  if (_state.load() != -5) return false;
  if ((uint32_t)(millis() - _started) < 20000UL) return true;
  _state = -4;
  return false;
}

bool DutchMqttClient::connect(const char *id, const char *user, const char *password,
                             const char *will_topic, uint8_t qos, bool retain, const char *will) {
  disconnect();
  _tls_error = 0;
  esp_mqtt_client_config_t config = {};
  config.host = _host.c_str();
  config.port = _port;
  config.path = "/mqtt";
  config.transport = MQTT_TRANSPORT_OVER_WSS;
  config.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
  config.client_id = id;
  config.username = user;
  config.password = password;
  config.lwt_topic = will_topic;
  config.lwt_msg = will;
  config.lwt_qos = qos;
  config.lwt_retain = retain;
  config.keepalive = 60;
  config.disable_auto_reconnect = true;
  config.network_timeout_ms = 10000;
  config.buffer_size = _buffer_size;
  config.cert_pem = DUTCH_MQTT_ROOTS;
  _client = esp_mqtt_client_init(&config);  // IDF copies strings, including JWT.
  _state = -5;
  _started = millis();
  if (!_client || esp_mqtt_client_register_event(_client, MQTT_EVENT_ANY, event, this) != ESP_OK ||
      esp_mqtt_client_start(_client) != ESP_OK) {
    disconnect();
    _state = -2;
  }
  return false;  // Completion arrives asynchronously in event().
}

void DutchMqttClient::disconnect() {
  if (_client) {
    esp_mqtt_client_stop(_client);
    esp_mqtt_client_destroy(_client);
    _client = nullptr;
  }
  _state = -1;
}

bool DutchMqttClient::publish(const char *topic, const char *payload, bool retain) {
  if (!connected() || !_client || esp_mqtt_client_get_outbox_size(_client) > 8192) return false;
  // Bound queued data and avoid socket waits in radio callbacks.
  return esp_mqtt_client_enqueue(_client, topic, payload, 0, 0, retain, true) >= 0;
}
#endif
