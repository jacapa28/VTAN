#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {
  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    perror("socket failed to open\n");
    return -1;
  }

  struct sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(5000);
  inet_pton(AF_INET, "192.168.50.2", &addr.sin_addr);

  char msg[] = "hello";
  char buf[2048];

  int s = sendto(fd, msg, strlen(msg), 0, (struct sockaddr *)&addr, sizeof(addr));
  if (s < 0) {
    perror("failed to send\n");
    return -1;
  }

  ssize_t n = recvfrom(fd, buf, sizeof(buf), 0, NULL, NULL);
  if (n < 0) {
    perror("failed to read reply\n");
    return -1;
  }
  printf("%.*s\n", (int)n, buf);
}