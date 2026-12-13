// Standalone host fixture for the firmware token encoder and MeshCore signing code.
#include <helpers/MQTTAuth.h>
#include <ed_25519.h>
#include <stdlib.h>

struct TestIdentity {
  uint8_t pub_key[32], private_key[64];
  TestIdentity() {
    uint8_t seed[32];
    for (unsigned i = 0; i < sizeof(seed); ++i) seed[i] = i;
    ed25519_create_keypair(pub_key, private_key, seed);
  }
  void sign(uint8_t *sig, const uint8_t *message, int len) const {
    ed25519_sign(sig, message, len, pub_key, private_key);
  }
};

int main(int argc, char **argv) {
  if (argc < 3) return 2;
  TestIdentity identity;
  char token[640];
  size_t capacity = argc > 3 ? strtoul(argv[3], nullptr, 10) : sizeof(token);
  if (capacity > sizeof(token)) return 2;
  if (!mqtt_auth::createToken(token, capacity, identity, argv[1], strtoul(argv[2], nullptr, 10))) return 1;
  puts(token);
}
