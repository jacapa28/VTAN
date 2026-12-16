#ifndef REPLAY_H
#define REPLAY_H

#include <stdint.h>

/**
 * @brief Checks that a received frame number is valid.
 * 
 * A frame number has to either be larger than all others received, 
 * or within an acceptable fixed window. It checks that it has not 
 * repeated to prevent replay attacks.
 * 
 * @param window Each bit represents the 64 numbers closest to the
 * highest received number to track if they have been used.
 * @param packet Pointer to the current received packet number.
 * @param highest Pointer to the highest frame number received.
 */
void check_valid_packet_number(uint64_t *window, uint64_t packet, uint64_t *highest);

#endif