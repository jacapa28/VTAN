#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "replay.h"

#define KEY_SIZE 32
#define PACKET_SIZE 2048
#define OVERHEAD 24

/*Stores data associated with a peer connection.*/
struct connection_data {
  int tun_fd;
  int udp_fd;
  struct sockaddr *dest_addr;
  uint8_t send_key[KEY_SIZE];
  uint8_t rec_key[KEY_SIZE];
  uint64_t send_counter;
  struct replay_window *rw;
};

/**
 * @brief Handles outgoing traffic by capturing it from a TUN interface, 
 * sealing it, and sending it to the destination address in the connection data.
 */
int handle_outgoing_traffic(struct connection_data *cd);

/**
 * @brief Handles incoming traffic by reading it from a UDP socket, unsealing 
 * it, and writing it onto a TUN interface.
 */
int handle_incoming_traffic(struct connection_data *cd);

#endif