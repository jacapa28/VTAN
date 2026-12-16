#include "replay.h"

#include <stdint.h>
#include <stdio.h>

void accept() {
    printf("the packet is accepted\n");
}

void reject() {
    printf("the packet is rejected\n");
}

void check_valid_packet_number(uint64_t *window, uint64_t packet, uint64_t *highest) {
  if (packet < *highest) {
    if (*highest - packet >= 64) {reject();}
    else {
      if ((*window & ((uint64_t)1 << (*highest - packet))) != 0) {reject();}
      else { 
        *window |= (uint64_t)1 << (*highest - packet);
        accept();
      }
    }
  } else if (packet > *highest) {
    if ((packet - *highest) >= 64) {*window = (uint64_t)1;}
    else {*window = ((*window << (packet-*highest)) | (uint64_t)1);}
    *highest = packet;
    accept();
  } 
  else {reject();}
}
