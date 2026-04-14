#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include "tun.h"

int tun_alloc(char *dev) {
    struct ifreq ifr;
    int fd, err;

    if ((fd = open("/dev/net/tun", O_RDWR)) < 0) {
        perror("Opening /dev/net/tun");
        return fd;
    }

    memset(&ifr, 0, sizeof(ifr));

    ifr.ifr_flags = IFF_TUN | IFF_NO_PI;

    if (*dev) {
        strncpy(ifr.ifr_name, dev, IFNAMSIZ);
    }

    if ((err = ioctl(fd, TUNSETIFF, (void *)&ifr)) < 0) {
        perror("ioctl(TUNSETIFF)");
        close(fd);
        return err;
    }

    strcpy(dev, ifr.ifr_name);
    printf("[TUN] Created interface: %s\n", dev);
    
    return fd;
}

int tun_read(int tun_fd, char *buf, int len) {
    int nread;
    
    nread = read(tun_fd, buf, len);
    if (nread < 0) {
        perror("Reading from TUN");
        return nread;
    }
    
    return nread;
}

int tun_write(int tun_fd, char *buf, int len) {
    int nwrite;
    
    nwrite = write(tun_fd, buf, len);
    if (nwrite < 0) {
        perror("Writing to TUN");
        return nwrite;
    }
    
    return nwrite;
}
