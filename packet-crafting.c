#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <arpa/inet.h>

/*
 * COMPLETE PACKET CRAFTING PROGRAM
 * Combines: String parsing, bit manipulation, and checksum calculation
 */

// =============================================================================
// PACKET STRUCTURE
// =============================================================================

struct udp_packet {
    struct iphdr ip;
    struct udphdr udp;
    char data[256];
};

// Pseudo-header for UDP checksum calculation
struct pseudo_header {
    uint32_t src_addr;
    uint32_t dest_addr;
    uint8_t zero;
    uint8_t protocol;
    uint16_t udp_length;
};

// =============================================================================
// STRING PARSING FUNCTIONS (Your Loop Approach)
// =============================================================================

// Convert IP string like "192.168.1.100" to 32-bit network byte order
uint32_t ip_string_to_network(char *ip_str) {
    uint8_t bytes[4] = {0, 0, 0, 0};
    int byte_index = 0;
    int current_num = 0;
    
    // Parse each character in the string
    for(int i = 0; ip_str[i] != '\0'; i++) {
        if(ip_str[i] >= '0' && ip_str[i] <= '9') {
            int digit = ip_str[i] - '0';
            current_num = current_num * 10 + digit;
        }
        else if(ip_str[i] == '.') {
            bytes[byte_index] = current_num;
            byte_index++;
            current_num = 0;
        }
    }
    // Don't forget the last byte (after the last '.')
    bytes[byte_index] = current_num;
    
    // Pack into 32-bit value using bit operations
    return (bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3];
}

// =============================================================================
// CHECKSUM CALCULATION (Bit Manipulation + Loops)
// =============================================================================

// Generic checksum function using Internet Checksum Algorithm
uint16_t calculate_checksum(uint16_t *buffer, int length) {
    uint32_t sum = 0;
    
    // Sum all 16-bit words (using loops for multiple values)
    while (length > 1) {
        sum += *buffer++;
        length -= 2;
    }
    
    // Handle odd byte if present (bit manipulation)
    if (length == 1) {
        sum += *((uint8_t*)buffer) << 8;
    }
    
    // Add carry bits back to sum (bit manipulation)
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    // Return one's complement (bit manipulation)
    return (uint16_t)(~sum);
}

// Calculate IP header checksum
uint16_t ip_checksum(struct iphdr *ip_header) {
    // Save original checksum and set to 0
    uint16_t original_checksum = ip_header->check;
    ip_header->check = 0;
    
    // Calculate checksum over entire IP header
    uint16_t checksum = calculate_checksum((uint16_t*)ip_header, ip_header->ihl * 4);
    
    // Restore original checksum
    ip_header->check = original_checksum;
    
    return checksum;
}

// Calculate UDP checksum (includes pseudo-header)
uint16_t udp_checksum(struct iphdr *ip_header, struct udphdr *udp_header, char *data) {
    struct pseudo_header pseudo;
    char *pseudo_packet;
    uint16_t udp_len = ntohs(udp_header->uh_ulen);
    int pseudo_packet_len = sizeof(struct pseudo_header) + udp_len;
    
    // Build pseudo-header
    pseudo.src_addr = ip_header->saddr;
    pseudo.dest_addr = ip_header->daddr;
    pseudo.zero = 0;
    pseudo.protocol = IPPROTO_UDP;
    pseudo.udp_length = udp_header->uh_ulen;
    
    // Allocate memory for pseudo-packet
    pseudo_packet = malloc(pseudo_packet_len);
    if (!pseudo_packet) {
        printf("Memory allocation failed\n");
        return 0;
    }
    
    // Copy pseudo-header, UDP header, and data (using loops)
    memcpy(pseudo_packet, &pseudo, sizeof(struct pseudo_header));
    memcpy(pseudo_packet + sizeof(struct pseudo_header), udp_header, sizeof(struct udphdr));
    memcpy(pseudo_packet + sizeof(struct pseudo_header) + sizeof(struct udphdr), 
           data, udp_len - sizeof(struct udphdr));
    
    // Set UDP checksum to 0 in the copy
    ((struct udphdr*)(pseudo_packet + sizeof(struct pseudo_header)))->uh_sum = 0;
    
    // Calculate checksum
    uint16_t checksum = calculate_checksum((uint16_t*)pseudo_packet, pseudo_packet_len);
    
    // UDP checksum of 0 is transmitted as 0xFFFF
    if (checksum == 0) {
        checksum = 0xFFFF;
    }
    
    // Cleanup
    free(pseudo_packet);
    
    return checksum;
}

// =============================================================================
// PACKET CRAFTING FUNCTION (Combines Everything)
// =============================================================================

void craft_packet(struct udp_packet *packet, char *src_ip_str, char *dst_ip_str, 
                  uint16_t src_port, uint16_t dst_port, char *message) {
    
    // Clear the packet structure
    memset(packet, 0, sizeof(struct udp_packet));
    
    int data_len = strlen(message);
    
    // Parse IP addresses using your string parsing approach
    uint32_t src_ip = ip_string_to_network(src_ip_str);
    uint32_t dst_ip = ip_string_to_network(dst_ip_str);
    
    // === BUILD IP HEADER (using bit operations for packed fields) ===
    
    // Pack version (4) and header length (5) into one byte using bit operations
    packet->ip.version = 4;
    packet->ip.ihl = 5;
    // Note: In the actual struct, version and ihl are bit fields
    // But we set them separately and they get packed automatically
    
    packet->ip.tos = 0;
    packet->ip.tot_len = htons(sizeof(struct iphdr) + sizeof(struct udphdr) + data_len);
    packet->ip.id = htons(12345);
    packet->ip.frag_off = 0;
    packet->ip.ttl = 64;
    packet->ip.protocol = IPPROTO_UDP;
    packet->ip.check = 0;  // Will calculate below
    packet->ip.saddr = src_ip;  // From your string parsing
    packet->ip.daddr = dst_ip;  // From your string parsing
    
    // === BUILD UDP HEADER ===
    
    packet->udp.uh_sport = htons(src_port);
    packet->udp.uh_dport = htons(dst_port);
    packet->udp.uh_ulen = htons(sizeof(struct udphdr) + data_len);
    packet->udp.uh_sum = 0;  // Will calculate below
    
    // === COPY MESSAGE DATA (using loop) ===
    
    for(int i = 0; i < data_len && i < 255; i++) {
        packet->data[i] = message[i];
    }
    packet->data[data_len < 255 ? data_len : 255] = '\0';
    
    // === CALCULATE CHECKSUMS ===
    
    // Calculate and set IP checksum
    packet->ip.check = htons(ip_checksum(&packet->ip));
    
    // Calculate and set UDP checksum
    packet->udp.uh_sum = htons(udp_checksum(&packet->ip, &packet->udp, packet->data));
}

// =============================================================================
// DISPLAY FUNCTIONS
// =============================================================================

void print_binary(uint8_t value, const char* label) {
    printf("%s: 0x%02X = ", label, value);
    for(int i = 7; i >= 0; i--) {
        printf("%d", (value >> i) & 1);
    }
    printf(" (%d decimal)\n", value);
}

void print_ip_header(struct iphdr *ip) {
    printf("\n=== IP HEADER ===\n");
    printf("Version:          %d\n", ip->version);
    printf("Header Length:    %d (IHL) = %d bytes\n", ip->ihl, ip->ihl * 4);
    printf("Type of Service:  %d (0x%02X)\n", ip->tos, ip->tos);
    printf("Total Length:     %d bytes\n", ntohs(ip->tot_len));
    printf("Identification:   %d (0x%04X)\n", ntohs(ip->id), ntohs(ip->id));
    printf("Fragment Offset:  %d\n", ntohs(ip->frag_off));
    printf("TTL:              %d\n", ip->ttl);
    printf("Protocol:         %d (UDP)\n", ip->protocol);
    printf("Header Checksum:  0x%04X (%d)\n", ntohs(ip->check), ntohs(ip->check));
    
    // Convert IP addresses back to readable format
    struct in_addr addr;
    addr.s_addr = ip->saddr;
    printf("Source IP:        %s (0x%08X)\n", inet_ntoa(addr), ntohl(ip->saddr));
    
    addr.s_addr = ip->daddr;
    printf("Dest IP:          %s (0x%08X)\n", inet_ntoa(addr), ntohl(ip->daddr));
}

void print_udp_header(struct udphdr *udp) {
    printf("\n=== UDP HEADER ===\n");
    printf("Source Port:      %d (0x%04X)\n", ntohs(udp->uh_sport), ntohs(udp->uh_sport));
    printf("Dest Port:        %d (0x%04X)\n", ntohs(udp->uh_dport), ntohs(udp->uh_dport));
    printf("UDP Length:       %d bytes\n", ntohs(udp->uh_ulen));
    printf("UDP Checksum:     0x%04X (%d)\n", ntohs(udp->uh_sum), ntohs(udp->uh_sum));
}

void print_data(char *data, int len) {
    printf("\n=== DATA PAYLOAD ===\n");
    printf("Message: \"%s\"\n", data);
    printf("Length: %d bytes\n", len);
    printf("Hex dump: ");
    for (int i = 0; i < len && i < 32; i++) {
        printf("%02X ", (unsigned char)data[i]);
        if ((i + 1) % 16 == 0) printf("\n          ");
    }
    printf("\n");
}

void verify_checksums(struct udp_packet *packet) {
    printf("\n=== CHECKSUM VERIFICATION ===\n");
    
    // Verify IP checksum
    uint16_t calculated_ip = ip_checksum(&packet->ip);
    uint16_t stored_ip = ntohs(packet->ip.check);
    printf("IP Checksum:\n");
    printf("  Stored:     0x%04X (%d)\n", stored_ip, stored_ip);
    printf("  Calculated: 0x%04X (%d)\n", calculated_ip, calculated_ip);
    printf("  Valid:      %s\n", (calculated_ip == stored_ip) ? "✓ YES" : "✗ NO");
    
    // Verify UDP checksum
    uint16_t calculated_udp = udp_checksum(&packet->ip, &packet->udp, packet->data);
    uint16_t stored_udp = ntohs(packet->udp.uh_sum);
    printf("\nUDP Checksum:\n");
    printf("  Stored:     0x%04X (%d)\n", stored_udp, stored_udp);
    printf("  Calculated: 0x%04X (%d)\n", calculated_udp, calculated_udp);
    printf("  Valid:      %s\n", (calculated_udp == stored_udp) ? "✓ YES" : "✗ NO");
}

// =============================================================================
// MAIN FUNCTION
// =============================================================================

int main(int argc, char *argv[]) {
    if (argc != 6) {
        printf("Usage: %s <src_ip> <dst_ip> <src_port> <dst_port> <message>\n", argv[0]);
        printf("Example: %s 192.168.1.100 10.0.0.50 5678 22222 \"Hello Network!\"\n", argv[0]);
        return 1;
    }
    
    // Parse command line arguments (using loops)
    char *src_ip_str = argv[1];
    char *dst_ip_str = argv[2];
    uint16_t src_port = atoi(argv[3]);
    uint16_t dst_port = atoi(argv[4]);
    char *message = argv[5];
    
    printf("=== PACKET CRAFTING DEMONSTRATION ===\n");
    printf("Source:      %s:%d\n", src_ip_str, src_port);
    printf("Destination: %s:%d\n", dst_ip_str, dst_port);
    printf("Message:     \"%s\"\n", message);
    
    // Create and craft the packet
    struct udp_packet packet;
    craft_packet(&packet, src_ip_str, dst_ip_str, src_port, dst_port, message);
    
    // Display all packet information
    print_ip_header(&packet.ip);
    print_udp_header(&packet.udp);
    print_data(packet.data, strlen(message));
    verify_checksums(&packet);
    
    // Show some bit manipulation examples
    printf("\n=== BIT MANIPULATION EXAMPLES ===\n");
    uint8_t version_ihl = (packet.ip.version << 4) | packet.ip.ihl;
    print_binary(version_ihl, "Version+IHL byte");
    printf("  Extracted Version: %d (upper 4 bits)\n", (version_ihl >> 4) & 0x0F);
    printf("  Extracted IHL:     %d (lower 4 bits)\n", version_ihl & 0x0F);
    
    printf("\n=== PACKET SUMMARY ===\n");
    printf("Total packet size: %ld bytes\n", 
           sizeof(struct iphdr) + sizeof(struct udphdr) + strlen(message));
    printf("IP header:  %ld bytes\n", sizeof(struct iphdr));
    printf("UDP header: %ld bytes\n", sizeof(struct udphdr));
    printf("Data:       %ld bytes\n", strlen(message));
    printf("\nPacket ready for transmission! ✓\n");
    
    return 0;
}