#!/bin/bash

# Virtual CAN Setup Script for Testing
# Creates virtual CAN interfaces for development/testing without hardware

set -e

echo "========================================"
echo "  Virtual CAN Setup for Testing"
echo "========================================"

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "Please run as root (sudo)"
    exit 1
fi

# Load vcan module
echo ""
echo "Loading vcan kernel module..."
modprobe vcan

# Create virtual CAN interfaces
echo ""
echo "Creating virtual CAN interfaces..."

# vcan0 - simulates CAN0 (Power Module)
if ! ip link show vcan0 &> /dev/null; then
    ip link add dev vcan0 type vcan
    echo "  Created vcan0"
fi
ip link set up vcan0
echo "  vcan0: UP"

# vcan1 - simulates CAN1 (SECC)
if ! ip link show vcan1 &> /dev/null; then
    ip link add dev vcan1 type vcan
    echo "  Created vcan1"
fi
ip link set up vcan1
echo "  vcan1: UP"

echo ""
echo "========================================"
echo "  Virtual CAN Ready"
echo "========================================"
echo ""
echo "Usage:"
echo "  Run ChargerController:  ./ChargerController -c vcan0 -s vcan1"
echo "  Monitor vcan0:          candump vcan0"
echo "  Monitor vcan1:          candump vcan1"
echo "  Send test frame:        cansend vcan0 123#DEADBEEF"
echo ""
echo "To remove virtual interfaces:"
echo "  sudo ip link delete vcan0"
echo "  sudo ip link delete vcan1"
echo ""
