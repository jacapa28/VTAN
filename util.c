#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "replay.h"
#include "util.h"
#include "crypto.h"

#define PACKET_SIZE 2048
#define OVERHEAD 24

int handle_outgoing_traffic(struct connection_data *cd) {
  uint8_t opened[PACKET_SIZE];
  uint8_t sealed[PACKET_SIZE+OVERHEAD];

  ssize_t read_n = read(cd->tun_fd, opened, sizeof(opened));
  if (read_n < 0) {
    perror("failed to read from tun");
    return -1;
  }

  ssize_t seal_n = seal_packet(sealed, sizeof(sealed), opened, (size_t)read_n, cd->send_counter++, cd->send_key);
  if (seal_n < 0) {
    fprintf(stderr, "failed to seal packet\n");
    return -1;
  }

  ssize_t send_n = sendto(cd->udp_fd, sealed, seal_n, 0, cd->dest_addr, sizeof(struct sockaddr));
  if (send_n < 0) {
    perror("failed to send over udp\n");
    return -1;
  }

  return 0;
}

int handle_incoming_traffic(struct connection_data *cd) {
  uint8_t opened[PACKET_SIZE];
  uint8_t sealed[PACKET_SIZE+OVERHEAD];

  ssize_t recv_n = recvfrom(cd->udp_fd, sealed, sizeof(sealed), 0, NULL, NULL);
  if (recv_n < 0) {
    perror("failed to read from udp");
    return -1;
  }

  uint64_t rec_counter;
  ssize_t open_n = open_packet(opened, sizeof(opened), sealed, recv_n, &rec_counter, cd->rec_key);
  if (open_n < 0) {
    fprintf(stderr, "failed to open packet\n");
    return -1;
  }

  if (accept_packet_number(cd->rw, rec_counter)) {
    ssize_t write_n = write(cd->tun_fd, opened, open_n);
    if (write_n < 0) {
      perror("failed to write to tun");
      return -1;
    }
  } else {
    fprintf(stderr, "replay attack detected\n");
  }

  return 0;
}