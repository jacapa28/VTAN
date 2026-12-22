#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

#include "tun.h"
#include "crypto.h"
#include "replay.h"
#include "util.h"

#define KEY_SIZE 32
#define PACKET_SIZE 2048
#define OVERHEAD 24

int main(int argc, char *argv[]) {
  if (argc < 3) {
    fprintf(stderr, "usage: ./vpn [destination address] [A or B] < *.key\n");
    return -1;
  }

  // read keys
  uint8_t keys[KEY_SIZE*2];
  ssize_t n = read(STDIN_FILENO, keys, sizeof(keys));
  if (n < 0) {
    perror("read failed");
    return -1;
  } else if (n < 64) {
    fprintf(stderr, "failed to read keys\n");
    return -1;
  }

  struct connection_data cd = {0};

  // setup keys with proper directions
  if (argv[2][0] == 'A') {
    memcpy(cd.send_key, keys, sizeof(cd.send_key));
    memcpy(cd.rec_key, keys+KEY_SIZE, sizeof(cd.rec_key));
  } else if (argv[2][0] == 'B') {
    memcpy(cd.send_key, keys+KEY_SIZE, sizeof(cd.send_key));
    memcpy(cd.rec_key, keys, sizeof(cd.rec_key));
  } else {
    fprintf(stderr, "usage: ./vpn [destination address] [A or B] < *.key\n");
    return -1;
  }

  // setup TUN interface to move packets in and out of program
  cd.tun_fd = tun_open("tun0");
  if (cd.tun_fd < 0) {
    fprintf(stderr, "tun_open failed\n");
    return -1;
  }

  // destination address at port 5000
  struct sockaddr_in dest_addr = {0};
  dest_addr.sin_family = AF_INET;
  dest_addr.sin_port = htons(5000);
  if (inet_pton(AF_INET, argv[1], &dest_addr.sin_addr) == 0) {
    fprintf(stderr, "invalid address given\n");
    return -1;
  } 
  cd.dest_addr = (struct sockaddr *)&dest_addr;

  // local address at port 5000
  struct sockaddr_in local_addr = {0};
  local_addr.sin_family = AF_INET;
  local_addr.sin_port = htons(5000);
  local_addr.sin_addr.s_addr = htonl(INADDR_ANY);

  // bind socket to local address
  cd.udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (cd.udp_fd < 0) {
    perror("failed to open socket");
    return -1;
  }
  if (bind(cd.udp_fd, (struct sockaddr *)&local_addr, sizeof(local_addr)) == -1) {
    perror("failed to bind socket");
    return -1;
  }

  // poll both the tun for outgoing reads and socket for incoming traffic
  struct pollfd fds[2] = {
    { .fd = cd.tun_fd, .events = POLLIN },
    { .fd = cd.udp_fd, .events = POLLIN },
  };

  cd.send_counter = 1;
  struct replay_window rw = {0};
  cd.rw = &rw;

  while (1) {
    // wait for something to change
    poll(fds, 2, -1);


    // handle outgoing traffic
    if (fds[0].revents & POLLIN) {
      handle_outgoing_traffic(&cd);
    }


    // handle incoming traffic
    if (fds[1].revents & POLLIN) {
      handle_incoming_traffic(&cd);
    }
  }
}