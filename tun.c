#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_tun.h>  
#include "tun.h"

int tun_open(const char *name) {
  int fd = open("/dev/net/tun", O_RDWR);
  if (fd < 0) {
    perror("failed to open /dev/net/tun\n");
    return -1;
  }

  struct ifreq ifr = {0};
  strncpy(ifr.ifr_name, name, IFNAMSIZ-1);
  ifr.ifr_flags = IFF_TUN | IFF_NO_PI;

  if (ioctl(fd, TUNSETIFF, &ifr) < 0) {
    perror("ioctl failed\n");
    close(fd);
    return -1;
  }

  return fd;
}