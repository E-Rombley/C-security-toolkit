#!/bin/bash
# VPN Client Setup Script

set -e

if [ "$EUID" -ne 0 ]; then 
    echo "Please run as root (sudo)"
    exit 1
fi

if [ $# -ne 1 ]; then
    echo "Usage: sudo $0 <server-ip>"
    exit 1
fi

SERVER_IP=$1

echo "========================================="
echo "VPN Client Setup"
echo "========================================="

# Check if client binary exists
if [ ! -f "./client" ]; then
    echo "Error: client binary not found"
    echo "Run 'make client' first"
    exit 1
fi

echo "Step 1: Starting VPN client..."
./client $SERVER_IP &
CLIENT_PID=$!
echo "Client started (PID: $CLIENT_PID)"

# Wait for TUN interface to be created
sleep 2

echo ""
echo "Step 2: Configuring TUN interface..."
ip addr add 10.8.0.2/24 dev tun0
ip link set tun0 up
ip route add 10.8.0.0/24 dev tun0
echo "TUN interface configured: 10.8.0.2/24"

echo ""
echo "========================================="
echo "VPN Client is running!"
echo "========================================="
echo ""
echo "Client IP: 10.8.0.2"
echo "Server IP: 10.8.0.1"
echo ""
echo "Test connection:"
echo "  ping 10.8.0.1"
echo ""
echo "To route ALL traffic through VPN:"
echo "  sudo ip route add default via 10.8.0.1 dev tun0"
echo ""
echo "To stop client:"
echo "  sudo kill $CLIENT_PID"
echo ""

# Keep script running
wait $CLIENT_PID
