#!/bin/bash

# CAN Interface Setup Script for Raspberry Pi
# This script configures the CAN interfaces for the charger controller
#
# Hardware Configuration:
#   CAN0: MXR100020 Power Module (125 kbps)
#   CAN1: DS_GQSE8821K SECC (500 kbps)

set -e

# CAN interface settings
CAN0_INTERFACE="can0"
CAN0_BITRATE="125000"  # 125 kbps for power module

CAN1_INTERFACE="can1"
CAN1_BITRATE="500000"  # 500 kbps for SECC

echo "========================================"
echo "  CAN Interface Setup Script"
echo "========================================"

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "Please run as root (sudo)"
    exit 1
fi

# Load CAN kernel modules
echo ""
echo "Loading CAN kernel modules..."
modprobe can
modprobe can_raw
modprobe can_dev

# For Raspberry Pi with MCP2515 CAN HAT
# Uncomment if using SPI-based CAN controller
# modprobe mcp251x

# Check if interfaces exist
setup_interface() {
    local iface=$1
    local bitrate=$2

    echo ""
    echo "Setting up ${iface} at ${bitrate} bps..."

    # Bring down if already up
    ip link set ${iface} down 2>/dev/null || true

    # Set bitrate and bring up
    ip link set ${iface} type can bitrate ${bitrate}
    ip link set ${iface} txqueuelen 1000
    ip link set ${iface} up

    # Verify
    if ip link show ${iface} | grep -q "UP"; then
        echo "  ${iface}: UP (bitrate: ${bitrate})"
    else
        echo "  ${iface}: FAILED to bring up"
        return 1
    fi
}

# Setup CAN0 (Power Module)
if ip link show ${CAN0_INTERFACE} &> /dev/null; then
    setup_interface ${CAN0_INTERFACE} ${CAN0_BITRATE}
else
    echo "Warning: ${CAN0_INTERFACE} not found"
fi

# Setup CAN1 (SECC)
if ip link show ${CAN1_INTERFACE} &> /dev/null; then
    setup_interface ${CAN1_INTERFACE} ${CAN1_BITRATE}
else
    echo "Warning: ${CAN1_INTERFACE} not found"
fi

echo ""
echo "========================================"
echo "  CAN Interface Status"
echo "========================================"
ip -details link show type can 2>/dev/null || echo "No CAN interfaces found"

echo ""
echo "Setup complete."
echo ""
echo "To test CAN interfaces:"
echo "  candump can0  # Monitor CAN0"
echo "  candump can1  # Monitor CAN1"
echo "  cansend can0 123#DEADBEEF  # Send test frame"
