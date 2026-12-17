#ifndef REPLAY_H
#define REPLAY_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Keeps track of used packet numbers to prevent replay attacks.
 * 
 * @param highest Largest packet number received.
 * @param seen 8 byte bitmap. Each byte represents 64 nearest numbers
 * to the largest packet number received. A 1 means that number has
 * been used and should not be accepted.
 */
struct replay_window {
  uint64_t highest;
  uint64_t seen;
};

/**
 * @brief Checks that a received frame number is valid and updates
 * the window.
 * 
 * A frame number must not repeat to prevent replay attacks. The
 * function checks if the number is larger than all others received,
 * or has not been used in recent history to allow for some frames
 * to come out of order.
 * 
 * @param rw replay_window pointer that holds the highest seen number
 * and the bitmap of nearby numbers and whether they were seen.
 * @param num The packet number to check.
 */
bool accept_packet_number(struct replay_window *rw, uint64_t num);

#endif