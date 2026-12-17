#include "replay.h"

#include <assert.h>
#include <stdio.h>

int main() {
    struct replay_window rw = {0};
    
    assert(accept_packet_number(&rw, 1000));
    assert(rw.highest == 1000);

    assert(accept_packet_number(&rw, 1004));
    assert(!accept_packet_number(&rw, 1000));
    assert(rw.highest == 1004);

    assert(!accept_packet_number(&rw, 940));
    assert(accept_packet_number(&rw, 1003));
    assert(rw.highest == 1004);
    assert(rw.seen == 19);
    
    printf("all tests succeeded.\n");
}