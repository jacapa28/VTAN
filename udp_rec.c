#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {
  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    perror("failed to open socket\n");
    return -1;
  }

  struct sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(5000);
  int a = inet_pton(AF_INET, "192.168.50.2", &addr.sin_addr);
  if (a < 0) {
    perror("failed to load destination address\n");
    return -1;
  }

  int b = bind(fd, (struct sockaddr *)&addr, sizeof(addr));
  if (b < 0) {
    perror("failed to bind socket\n");
    return -1;
  }

  printf("bind successful\n");

  char buf[2048];

  struct sockaddr_in from;
  socklen_t from_len = sizeof(from);
  char msg[] = "reply";

  while (1) {
    int n = recvfrom(fd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &from_len);
    if (n < 0) {
      perror("failed to read from socket\n");
      return -1;
    }

    printf("%.*s\n", n, buf);
    int s = sendto(fd, msg, strlen(msg), 0, (struct sockaddr *)&from, from_len);
    if (s < 0) {
      perror("failed to send reply\n");
      return -1;
    }
  }
}