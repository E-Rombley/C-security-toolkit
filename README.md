# C-security-toolkit
Displaying my knowledge and understanding of low-level tools 

# Pi-VPN — Self-Hosted Privacy Network in C

A custom VPN built from scratch in C, running on a Raspberry Pi. No third-party services, no outside influence — fully maintained and hosted by me.

## What it does

Creates an isolated, encrypted peer-to-peer network between connected devices. Traffic routes through my Raspberry Pi, masking the host IP and keeping connections private. Think Tor-like in concept, but built and controlled by hand.

## Why I built it

Most VPNs hand your data to someone else's server. I wanted full control — from the code to the hardware it runs on. Building it myself also meant understanding exactly how traffic flows, how encryption works at the packet level, and how to keep it running without relying on anyone else.

## How it works

- Uses TUN/TAP interfaces to handle VPN traffic at the OS level
- Multi-threaded — handles multiple connections without blocking
- Encrypts traffic between client and server (Raspberry Pi)
- Routes all traffic through the Pi, changing the apparent IP of connected devices
- Built on raw socket programming and Linux networking internals

## Stack

- Language: C
- Platform: Raspberry Pi (Linux)
- Networking: TUN interfaces, raw sockets, iptables
- Concurrency: Multi-threading

## Setup

```bash
# Enable IP forwarding on the Pi
sudo sysctl -w net.ipv4.ip_forward=1

# Compile
gcc -o vpn_server vpn_server.c -lpthread
gcc -o vpn_client vpn_client.c -lpthread

# Run server on Pi
sudo ./vpn_server

# Run client on your machine
sudo ./vpn_client <pi_ip>
```

## What I learned

Low-level networking is just socket programming with layers on top. Once you understand how packets move through a TUN interface and how to encrypt them before they leave, everything else falls into place.

---

> Built for learning, privacy, and full control over my own network.

---------------------------------------------------------------------------------------------------------------------

# Packet Crafter — Raw TCP/UDP Packet Crafting in C

A low-level packet crafting tool built in C. Manually constructs IP and TCP/UDP headers from scratch, without relying on high-level libraries.

## What it does

Crafts custom network packets at the raw socket level. Builds IP and TCP headers manually, handles byte order conversions by hand, and sends packets directly to a target. Designed to understand how packets are structured and how buffer boundaries can be pushed to open a shell on a target device.

## Why I built it

To understand what actually happens below the surface of normal network communication. Most tools abstract this away — I wanted to know exactly how a packet is built, bit by bit, before it hits the wire.

## How it works

- Implements custom `htons()` and `htonl()` without using stdlib — byte shifting by hand
- Parses IP address strings manually into 32-bit integers
- Constructs raw IP + TCP/UDP headers using C structs
- Sends crafted packets via raw sockets (`SOCK_RAW`)
- Shifts bits until the buffer limit is reached — the basis for understanding buffer overflow exploitation

## Stack

- Language: C
- Networking: Raw sockets, manual header construction
- Concepts: Bit manipulation, byte order, TCP/IP internals, buffer overflows

## Usage

```bash
# Compile
gcc -o packet_crafter packet_crafter.c

# Run
sudo ./packet_crafter <src_ip> <target_ip> <src_port> <dest_port>

# Example
sudo ./packet_crafter 192.168.1.10 192.168.1.20 5678 22222
```

## What I learned

Everything in networking is just bytes in a specific order. Understanding how to move those bytes manually — shifting, masking, converting — makes you understand protocols at a level that most people never touch.

---

> Built for understanding exploit development and low-level network internals.

---------------------------------------------------------------------------------------------------------------------

# Bit Manipulation Tools — Hex Shifting in C

A collection of low-level bit manipulation utilities written in C. Shifts and masks hex values at the byte level — the foundation for understanding how data moves in memory and over networks.

## What it does

Manipulates hex values by shifting them byte by byte. Covers the core operations that show up everywhere in low-level programming — network protocols, exploit development, encryption, and packet crafting.

## Why I built it

Before you can understand buffer overflows or craft packets, you need to understand how bits and bytes actually move. This was me getting comfortable with that before building anything more complex.

## Core operations covered

- Bit shifting (`<<`, `>>`) — moving hex values left and right by byte positions
- Bitwise masking (`&`, `|`) — isolating or combining specific bits
- Manual byte order conversion — the same logic behind `htons()` and `htonl()`
- Hex value inspection — understanding what's at each byte position in memory

## Example

```c
// Manually swap byte order of a 16-bit value (like htons)
uint16_t htons_manual(uint16_t val) {
    return (val & 0xFF00) >> 8 | (val & 0x00FF) << 8;
}

// Isolate the high byte
uint8_t high_byte = (value & 0xFF00) >> 8;

// Isolate the low byte
uint8_t low_byte = value & 0x00FF;
```

## Stack

- Language: C
- Concepts: Bit shifting, masking, hex arithmetic, byte order

## What I learned

Shifting hex values by bytes isn't just a trick — it's how everything works under the hood. Once this clicks, network protocols and memory layouts stop being magic.

---

> The unglamorous foundation that makes everything else possible.
