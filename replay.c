#include "replay.h"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>


struct replay_window {
  uint64_t highest;
  uint64_t seen;
};


bool accept_packet_number(struct replay_window *rw, uint64_t num) {
  if (num < rw->highest) {
    if (rw->highest - num >= 64) {return false;}
    else {
      if ((rw->seen & ((uint64_t)1 << (rw->highest - num))) != 0) {return false;}
      else { 
        rw->seen |= (uint64_t)1 << (rw->highest - num);
        return true;
      }
    }
  } else if (num > rw->highest) {
    if ((num - rw->highest) >= 64) {rw->seen = (uint64_t)1;}
    else {rw->seen = ((rw->seen << (num-rw->highest)) | (uint64_t)1);}
    rw->highest = num;
    return true;
  } 
  else {return false;}
}
