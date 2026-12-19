#include "crypto.h"

#include <assert.h>
#include <sodium.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define KEY_LEN     crypto_aead_chacha20poly1305_ietf_KEYBYTES
#define PLAIN_LEN   6
#define SEALED_LEN  (PLAIN_LEN + 24)

static const uint8_t PLAIN[PLAIN_LEN] = {1, 2, 3, 4, 5, 6};

static const uint64_t COUNTER = 0x0102030405060708ULL;

static void make_sealed(uint8_t sealed[SEALED_LEN], uint8_t key[KEY_LEN]) {
    crypto_aead_chacha20poly1305_ietf_keygen(key);
    ssize_t n = seal_packet(sealed, SEALED_LEN, PLAIN, PLAIN_LEN, COUNTER, key);
    assert(n == SEALED_LEN);
}

static void test_round_trip(void) {
    uint8_t key[KEY_LEN], sealed[SEALED_LEN], opened[PLAIN_LEN] = {0};
    uint64_t counter = 0;
    make_sealed(sealed, key);

    ssize_t n = open_packet(opened, sizeof(opened), sealed, sizeof(sealed), &counter, key);

    assert(n == PLAIN_LEN);
    assert(memcmp(opened, PLAIN, PLAIN_LEN) == 0);
    assert(counter == COUNTER);
}

static void test_empty_packet_round_trip(void) {
    uint8_t key[KEY_LEN], sealed[24], opened[1];
    uint64_t counter = 0;
    crypto_aead_chacha20poly1305_ietf_keygen(key);

    ssize_t sealed_len = seal_packet(sealed, sizeof(sealed), PLAIN, 0, COUNTER, key);
    assert(sealed_len == 24);

    ssize_t n = open_packet(opened, sizeof(opened), sealed, sizeof(sealed), &counter, key);
    assert(n == 0);
    assert(counter == COUNTER);
}

static void test_rejects_any_flipped_bit(void) {
    uint8_t key[KEY_LEN], sealed[SEALED_LEN], opened[PLAIN_LEN];
    make_sealed(sealed, key);

    for (size_t i = 0; i < sizeof(sealed); i++) {
        uint64_t counter = 99;
        sealed[i] ^= 1;
        ssize_t n = open_packet(opened, sizeof(opened), sealed, sizeof(sealed), &counter, key);
        assert(n == -1);
        assert(counter == 99);
        sealed[i] ^= 1;
    }
}

static void test_rejects_wrong_key(void) {
    uint8_t key[KEY_LEN], wrong_key[KEY_LEN], sealed[SEALED_LEN], opened[PLAIN_LEN];
    uint64_t counter;
    make_sealed(sealed, key);
    crypto_aead_chacha20poly1305_ietf_keygen(wrong_key);

    ssize_t n = open_packet(opened, sizeof(opened), sealed, sizeof(sealed), &counter, wrong_key);
    assert(n == -1);
}

static void test_rejects_short_packet(void) {
    uint8_t key[KEY_LEN], opened[PLAIN_LEN];
    uint8_t packet[3] = {0};
    uint64_t counter;
    crypto_aead_chacha20poly1305_ietf_keygen(key);

    ssize_t n = open_packet(opened, SIZE_MAX, packet, sizeof(packet), &counter, key);
    assert(n == -1);
}

static void test_open_rejects_small_output(void) {
    uint8_t key[KEY_LEN], sealed[SEALED_LEN], opened[PLAIN_LEN - 1];
    uint64_t counter;
    make_sealed(sealed, key);

    ssize_t n = open_packet(opened, sizeof(opened), sealed, sizeof(sealed), &counter, key);
    assert(n == -1);
}

static void test_seal_rejects_small_output(void) {
    uint8_t key[KEY_LEN], sealed[SEALED_LEN - 1];
    crypto_aead_chacha20poly1305_ietf_keygen(key);

    ssize_t n = seal_packet(sealed, sizeof(sealed), PLAIN, PLAIN_LEN, COUNTER, key);
    assert(n == -1);
}

int main(void) {
    if (sodium_init() < 0) {
        fprintf(stderr, "sodium_init failed\n");
        return 1;
    }

    test_round_trip();
    test_empty_packet_round_trip();
    test_rejects_any_flipped_bit();
    test_rejects_wrong_key();
    test_rejects_short_packet();
    test_open_rejects_small_output();
    test_seal_rejects_small_output();

    printf("all crypto tests passed\n");
    return 0;
}