#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

#include "tun.h"

int main(int argc, char *argv[]) {

  // setup TUN interface to move packets in and out of program
  int tun_fd = tun_open("tun0");
  if (tun_fd < 0) {
    perror("tun_open failed\n");
    return -1;
  }

  // destination address at port 5000
  struct sockaddr_in dest_addr = {0};
  dest_addr.sin_family = AF_INET;
  dest_addr.sin_port = htons(5000);
  if (inet_pton(AF_INET, argv[1], &dest_addr.sin_addr) == 0) {
    perror("invalid address given\n");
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
    perror("failed to open socket\n");
    return -1;
  }
  if (bind(udp_fd, (struct sockaddr *)&local_addr, sizeof(local_addr)) == -1) {
    perror("failed to bind socket\n");
    return -1;
  }

  // poll both the tun for outgoing reads and socket for incoming traffic
  struct pollfd fds[2] = {
    { .fd = tun_fd, .events = POLLIN },
    { .fd = udp_fd, .events = POLLIN },
  };

  char out[2048];
  char in[2048];

  while (1) {
    // wait for something to change
    poll(fds, 2, -1);


    // handle outgoing traffic
    if (fds[0].revents & POLLIN) {
      ssize_t n = read(tun_fd, out, sizeof(out));
      if (n < 0) {
        perror("failed to read from tun\n");
        return -1;
      }

      ssize_t send_n = sendto(udp_fd, out, n, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
      if (send_n < 0) {
        perror("failed to send over udp\n");
        return -1;
      }
    }


    // handle incoming traffic
    if (fds[1].revents & POLLIN) {
      ssize_t n = recvfrom(udp_fd, in, sizeof(in), 0, NULL, NULL);
      if (n < 0) {
        perror("failed to read from udp\n");
        return -1;
      }

      ssize_t write_n = write(tun_fd, in, n);
      if (write_n < 0) {
        perror("failed to write to tun\n");
        return -1;
      }
    }
  }
}