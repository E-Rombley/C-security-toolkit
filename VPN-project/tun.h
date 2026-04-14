#ifndef TUN_H
#define TUN_H

#include <stdint.h>

// Create and configure a TUN interface
int tun_alloc(char *dev);

// Read from TUN interface
int tun_read(int tun_fd, char *buf, int len);

// Write to TUN interface
int tun_write(int tun_fd, char *buf, int len);

#endif
