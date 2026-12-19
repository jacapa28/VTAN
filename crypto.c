#include "crypto.h"

#include <stdio.h>
#include <stdint.h>
#include <sodium.h>

#define COUNTER_LEN 8
#define NONCE_LEN 12
#define TAG_LEN 16
#define OVERHEAD (COUNTER_LEN + TAG_LEN)

static void store_le64(uint8_t *dst, uint64_t val) {
  for (int i = 0; i < 8; i++) {
    *(dst+i) = (uint8_t)(val >> (8*i));
  }
}

ssize_t seal_packet(
  uint8_t *out, size_t out_cap, 
  const uint8_t *packet, size_t packet_len, 
  uint64_t counter, const uint8_t *key) {

  if (out_cap < (packet_len + OVERHEAD)) {return -1;}

  store_le64(out, counter);

  uint8_t nonce[NONCE_LEN] = {0};
  store_le64(nonce, counter);

  crypto_aead_chacha20poly1305_ietf_encrypt(
    out+COUNTER_LEN, (unsigned long long *)&out_cap, packet, packet_len, NULL, 0, NULL, nonce, key);

  return (ssize_t)(packet_len + OVERHEAD);
}

ssize_t open_packet(
  uint8_t *out, size_t out_cap, 
  const uint8_t *sealed_packet, size_t sealed_packet_len, 
  uint64_t *counter, const uint8_t *key) {
  
  if (sealed_packet_len < OVERHEAD || out_cap < (sealed_packet_len - OVERHEAD))  {return -1;}

  uint8_t nonce[NONCE_LEN] = {0};
  for (int i = 0; i < COUNTER_LEN; i++) {
    nonce[i] = *(sealed_packet+i);
  }

  if (crypto_aead_chacha20poly1305_ietf_decrypt(
    out, (unsigned long long *)&out_cap, NULL, sealed_packet+COUNTER_LEN, 
    sealed_packet_len-COUNTER_LEN, NULL, 0, nonce, key) == -1) {return -1;}

  uint64_t counter_val = 0;
  for (int i = 0; i < COUNTER_LEN; i++) {
    counter_val |= (uint64_t)sealed_packet[i] << (8 * i);
  }
  *counter = counter_val;

  return (ssize_t)(sealed_packet_len-OVERHEAD);
}