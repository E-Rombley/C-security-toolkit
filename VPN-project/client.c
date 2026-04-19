#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/select.h>
#include "tun.h"
#include <net/if.h>


#define BUFFER_SIZE 2000
#define PORT 5555

void print_packet_summary(unsigned char *buffer, int len) {
    if (len < 20) {
        printf("Short packet (%d bytes)\n", len);
        return;
    }
    
    struct iphdr *iph = (struct iphdr *)buffer;
    
    struct in_addr src, dst;
    src.s_addr = iph->saddr;
    dst.s_addr = iph->daddr;
    
    printf("IPv4 %s -> %s (%d bytes)\n",
           inet_ntoa(src),
           inet_ntoa(dst),
           len);
}

int main(int argc, char *argv[]) {
    char tun_name[IFNAMSIZ];
    int tun_fd, sock_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    unsigned char buffer[BUFFER_SIZE];
    fd_set readfds;
    int max_fd;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <server_ip>\n", argv[0]);
        exit(1);
    }

    printf("========================================\n");
    printf("VPN Client Starting...\n");
    printf("========================================\n");

    memset(tun_name, 0, IFNAMSIZ);
    strcpy(tun_name, "tun0");
    
    tun_fd = tun_alloc(tun_name);
    if (tun_fd < 0) {
        fprintf(stderr, "Error creating TUN interface\n");
        exit(1);
    }

    printf("[CLIENT] TUN interface created: %s\n", tun_name);
    printf("[CLIENT] Configure with:\n");
    printf("         sudo ip addr add 10.8.0.2/24 dev %s\n", tun_name);
    printf("         sudo ip link set %s up\n", tun_name);
    printf("         sudo ip route add 10.8.0.0/24 dev %s\n", tun_name);
    printf("\n");

    // Create UDP socket
    sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    
    if (inet_pton(AF_INET, argv[1], &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid server address\n");
        exit(1);
    }

    printf("[CLIENT] Connecting to server: %s:%d\n", argv[1], PORT);
    
    const char *hello = "HELLO";
    sendto(sock_fd, hello, strlen(hello), 0,
           (struct sockaddr *)&server_addr, sizeof(server_addr));
    
    printf("[CLIENT] Connection established\n");
    printf("========================================\n\n");

    max_fd = (tun_fd > sock_fd) ? tun_fd : sock_fd;

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(tun_fd, &readfds);
        FD_SET(sock_fd, &readfds);

        int ret = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        if (ret < 0) {
            perror("select");
            break;
        }

        // Packet from TUN -> send to server
        if (FD_ISSET(tun_fd, &readfds)) {
            int nread = tun_read(tun_fd, (char *)buffer, BUFFER_SIZE);
            if (nread < 0) {
                break;
            }

            printf("[TUN->SERVER] ");
            print_packet_summary(buffer, nread);

            int nsent = sendto(sock_fd, buffer, nread, 0,
                             (struct sockaddr *)&server_addr, sizeof(server_addr));
            if (nsent < 0) {
                perror("sendto");
            }
        }

        if (FD_ISSET(sock_fd, &readfds)) {
            int nread = recvfrom(sock_fd, buffer, BUFFER_SIZE, 0,
                               (struct sockaddr *)&client_addr, &addr_len);
            if (nread < 0) {
                perror("recvfrom");
                continue;
            }

            printf("[SERVER->TUN] ");
            print_packet_summary(buffer, nread);

            int nwrite = tun_write(tun_fd, (char *)buffer, nread);
            if (nwrite < 0) {
                break;
            }
        }
    }

    close(tun_fd);
    close(sock_fd);
    
    return 0;
}
