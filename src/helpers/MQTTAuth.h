#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// MeshCore's JWT variant uses base64url JSON and a HEX Ed25519 signature.
// Contract: https://github.com/Cisien/meshcoretomqtt/blob/main/auth_token.py
namespace mqtt_auth {
inline void hex(char *out, const uint8_t *in, size_t len) {
  const char *digits = "0123456789ABCDEF";
  for (size_t i = 0; i < len; ++i) {
    *out++ = digits[in[i] >> 4];
    *out++ = digits[in[i] & 15];
  }
  *out = 0;
}

inline bool base64url(char *out, size_t capacity, const char *input) {
  const char *digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  size_t len = strlen(input), pos = 0;
  if (capacity <= (len * 8 + 5) / 6) return false;
  uint32_t bits = 0;
  int count = 0;
  for (size_t i = 0; i < len; ++i) {
    bits = (bits << 8) | (uint8_t)input[i];
    count += 8;
    while (count >= 6) {
      count -= 6;
      out[pos++] = digits[(bits >> count) & 63];
    }
  }
  if (count) out[pos++] = digits[(bits << (6 - count)) & 63];
  out[pos] = 0;
  return true;
}

template<class Identity>
bool createToken(char *out, size_t capacity, const Identity& identity,
                 const char *audience, uint32_t now) {
  if (now < 1700000000UL || now > UINT32_MAX - 3600UL) return false;
  // Audience is a DNS hostname, never arbitrary JSON.
  size_t host_len = strlen(audience);
  if (!host_len || host_len > 127) return false;
  for (size_t i = 0; i < host_len; ++i) {
    char c = audience[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '.' || c == '-')) return false;
  }
  char public_key[65], payload[320], encoded[432];
  hex(public_key, identity.pub_key, 32);
  int n = snprintf(payload, sizeof(payload),
      "{\"publicKey\":\"%s\",\"iat\":%lu,\"exp\":%lu,\"aud\":\"%s\"}",
      public_key, (unsigned long)now, (unsigned long)(now + 3600), audience);
  if (n < 0 || n >= (int)sizeof(payload) || !base64url(encoded, sizeof(encoded), payload)) return false;
  n = snprintf(out, capacity, "eyJhbGciOiJFZDI1NTE5IiwidHlwIjoiSldUIn0.%s", encoded);
  if (n < 0 || (size_t)n + 130 > capacity) return false;
  uint8_t signature[64];
  identity.sign(signature, (const uint8_t *)out, n);
  out[n] = '.';
  hex(out + n + 1, signature, sizeof(signature));
  return true;
}
}  // namespace mqtt_auth
