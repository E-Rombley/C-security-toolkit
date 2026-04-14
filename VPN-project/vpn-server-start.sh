#!/bin/bash
# VPN Server Setup Script for Raspberry Pi

set -e

echo "========================================="
echo "VPN Server Setup"
echo "========================================="

if [ "$EUID" -ne 0 ]; then 
    echo "Please run as root (sudo)"
    exit 1
fi

# Check if server binary exists
if [ ! -f "./server" ]; then
    echo "Error: server binary not found"
    echo "Run 'make server' first"
    exit 1
fi

echo "Step 1: Starting VPN server..."
./server &
SERVER_PID=$!
echo "Server started (PID: $SERVER_PID)"

# Wait for TUN interface to be created
sleep 2

echo ""
echo "Step 2: Configuring TUN interface..."
ip addr add 10.8.0.1/24 dev tun0
ip link set tun0 up
echo "TUN interface configured: 10.8.0.1/24"

echo ""
echo "Step 3: Enabling IP forwarding..."
sysctl -w net.ipv4.ip_forward=1

echo ""
echo "Step 4: Setting up NAT..."
# Get the main network interface (not lo, not tun)
MAIN_IF=$(ip route | grep default | awk '{print $5}')
echo "Main interface detected: $MAIN_IF"

# Clear old NAT rules for this subnet
iptables -t nat -D POSTROUTING -s 10.8.0.0/24 -o $MAIN_IF -j MASQUERADE 2>/dev/null || true

# Add NAT rule
iptables -t nat -A POSTROUTING -s 10.8.0.0/24 -o $MAIN_IF -j MASQUERADE

# Allow forwarding
iptables -A FORWARD -i tun0 -o $MAIN_IF -j ACCEPT 2>/dev/null || true
iptables -A FORWARD -i $MAIN_IF -o tun0 -m state --state RELATED,ESTABLISHED -j ACCEPT 2>/dev/null || true

echo "NAT configured on $MAIN_IF"

echo ""
echo "========================================="
echo "VPN Server is running!"
echo "========================================="
echo ""
echo "Server IP: 10.8.0.1"
echo "Listening on port: 5555 (UDP)"
echo ""
echo "On client, run:"
echo "  sudo ./client <server-ip>"
echo ""
echo "To stop server:"
echo "  sudo kill $SERVER_PID"
echo ""
echo "Check NAT rules:"
echo "  sudo iptables -t nat -L POSTROUTING -v -n"
echo ""

# Keep script running
wait $SERVER_PID
