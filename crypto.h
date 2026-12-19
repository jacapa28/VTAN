#ifndef CRYPTO_H
#define CRYPTO_H

#include <stdio.h>
#include <stdint.h>

/**
 * @brief Takes a packet, counter, and key and formats a sealed
 * packet for transport on the network. Returns size of the
 * sealed packet.
 * 
 * A sealed packet has the counter at the beginning followed by
 * the ciphertext of the packet using the provided key and the 
 * counter as the nonce.
 * 
 * @param out Buffer to hold the sealed packet.
 * @param out_cap Size of the output buffer.
 * @param packet Contents of the packet.
 * @param packet_len Size of the packet.
 * @param counter 8 byte counter.
 * @param key 32 byte key stored in array of uint8_t.
 */
ssize_t seal_packet(
  uint8_t *out, size_t out_cap, 
  const uint8_t *packet, size_t packet_len, 
  uint64_t counter, const uint8_t *key);

/**
 * @brief Takes a sealed packet, checks if it authenticates using
 * the private key, and stores the decrypted packet contents in out
 * and stores the counter used by the sealed packet in counter.
 * Returns the size of the decrypted packet.
 * 
 * @param out Buffer for decrypted packet contents.
 * @param out_cap Size of out buffer.
 * @param sealed_packet Contents of the sealed packet.
 * @param sealed_packet_len Size of the sealed packet.
 * @param counter Address to store the counter used by the sealed packet.
 * @param key 32 byte key stored in an array of uint8_t.
 */
ssize_t open_packet(
  uint8_t *out, size_t out_cap, 
  const uint8_t *sealed_packet, size_t sealed_packet_len, 
  uint64_t *counter, const uint8_t *key);

#endif