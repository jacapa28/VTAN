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

  uint8_t send_key[KEY_SIZE];
  uint8_t rec_key[KEY_SIZE];

  // setup keys with proper directions
  if (argv[2][0] == 'A') {
    memcpy(send_key, keys, sizeof(send_key));
    memcpy(rec_key, keys+KEY_SIZE, sizeof(rec_key));
  } else if (argv[2][0] == 'B') {
    memcpy(send_key, keys+KEY_SIZE, sizeof(send_key));
    memcpy(rec_key, keys, sizeof(rec_key));
  } else {
    fprintf(stderr, "usage: ./vpn [destination address] [A or B] < *.key\n");
    return -1;
  }

  // setup TUN interface to move packets in and out of program
  int tun_fd = tun_open("tun0");
  if (tun_fd < 0) {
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

  // local address at port 5000
  struct sockaddr_in local_addr = {0};
  local_addr.sin_family = AF_INET;
  local_addr.sin_port = htons(5000);
  local_addr.sin_addr.s_addr = htonl(INADDR_ANY);

  // bind socket to local address
  int udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (udp_fd < 0) {
    perror("failed to open socket");
    return -1;
  }
  if (bind(udp_fd, (struct sockaddr *)&local_addr, sizeof(local_addr)) == -1) {
    perror("failed to bind socket");
    return -1;
  }

  // poll both the tun for outgoing reads and socket for incoming traffic
  struct pollfd fds[2] = {
    { .fd = tun_fd, .events = POLLIN },
    { .fd = udp_fd, .events = POLLIN },
  };

  uint8_t sealed[PACKET_SIZE+OVERHEAD];
  uint8_t opened[PACKET_SIZE];
  uint64_t send_counter = 1;
  struct replay_window rw = {0};

  while (1) {
    // wait for something to change
    poll(fds, 2, -1);


    // handle outgoing traffic
    if (fds[0].revents & POLLIN) {
      ssize_t read_n = read(tun_fd, opened, sizeof(opened));
      if (read_n < 0) {
        perror("failed to read from tun");
        continue;
      }

      ssize_t seal_n = seal_packet(sealed, sizeof(sealed), opened, (size_t)read_n, send_counter++, send_key);
      if (seal_n < 0) {
        fprintf(stderr, "failed to seal packet\n");
        continue;
      }

      ssize_t send_n = sendto(udp_fd, sealed, seal_n, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
      if (send_n < 0) {
        perror("failed to send over udp\n");
        continue;
      }
    }


    // handle incoming traffic
    if (fds[1].revents & POLLIN) {
      ssize_t recv_n = recvfrom(udp_fd, sealed, sizeof(sealed), 0, NULL, NULL);
      if (recv_n < 0) {
        perror("failed to read from udp");
        continue;
      }

      uint64_t rec_counter;
      ssize_t open_n = open_packet(opened, sizeof(opened), sealed, recv_n, &rec_counter, rec_key);
      if (open_n < 0) {
        fprintf(stderr, "failed to open packet\n");
        continue;
      }

      if (accept_packet_number(&rw, rec_counter)) {
        ssize_t write_n = write(tun_fd, opened, open_n);
        if (write_n < 0) {
          perror("failed to write to tun");
          continue;
        }
      } else {
        fprintf(stderr, "replay attack detected\n");
      }
    }
  }
}