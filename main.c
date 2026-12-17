#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "tun.h"

int main() {
    int fd = tun_open("tun0");
    if (fd < 0) {
        perror("tun_open failed\n");
        return -1;
    }

    printf("tun_open succeeded.\n");
    
    unsigned char buf[2048];
    unsigned char reply[2048];
    while (1) {
        int num = read(fd, buf, sizeof(buf));
        if (num < 0) {
            perror("read failed\n");
            return -1;
        }
        for (int i = 0; i < num; i++) {
            printf("%02x", buf[i]);
        }
        printf("\n");

        memcpy(reply, buf, 12);
        memcpy(reply+12, buf+16, 4);
        memcpy(reply+16, buf+12, 4);
        memcpy(reply+20, buf+20, 2028);
        
        int r = write(fd, reply, sizeof(reply));
        if (r < 0) {
            perror("write failed\n");
            return -1;
        }
        printf("REPLY SENT\n\n");
    }
}