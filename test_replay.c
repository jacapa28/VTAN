#include "replay.h"

#include <stdint.h>
#include <stdio.h>

int main() {
    uint64_t window = (uint64_t)1;
    uint64_t highest = (uint64_t)1000;
    check_valid_packet_number(&window, (uint64_t)1003, &highest);
    check_valid_packet_number(&window, (uint64_t)1000, &highest);
    check_valid_packet_number(&window, (uint64_t)1004, &highest);
    check_valid_packet_number(&window, (uint64_t)1003, &highest);
    check_valid_packet_number(&window, (uint64_t)900, &highest);
    printf("highest: %lld\n", highest);
    printf("window: %lld\n", window);
}