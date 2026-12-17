#include <stdio.h>

#include "tun.h"

int main() {
    tun_open("tun0");

    printf("tun_open succeeded.\n");
    getchar();
}