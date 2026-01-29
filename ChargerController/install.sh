#!/bin/bash

# ChargerController Installation Script for Raspberry Pi
# Run as root: sudo ./install.sh

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
INSTALL_DIR="/usr/local/bin"
SERVICE_DIR="/etc/systemd/system"

echo "========================================"
echo "  ChargerController Installation"
echo "========================================"

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "Please run as root (sudo ./install.sh)"
    exit 1
fi

# Check if build exists
if [ ! -f "${SCRIPT_DIR}/build/ChargerController" ]; then
    echo "Error: ChargerController binary not found."
    echo "Please build first: ./build.sh"
    exit 1
fi

# Install dependencies
echo ""
echo "Installing dependencies..."
apt-get update
apt-get install -y can-utils libqt5core5a libqt5network5

# Install binaries
echo ""
echo "Installing binaries..."
cp "${SCRIPT_DIR}/build/ChargerController" "${INSTALL_DIR}/"
chmod +x "${INSTALL_DIR}/ChargerController"
echo "  Installed: ${INSTALL_DIR}/ChargerController"

# Install CAN setup script
cp "${SCRIPT_DIR}/scripts/setup_can.sh" "${INSTALL_DIR}/"
chmod +x "${INSTALL_DIR}/setup_can.sh"
echo "  Installed: ${INSTALL_DIR}/setup_can.sh"

# Install systemd service
echo ""
echo "Installing systemd service..."
cp "${SCRIPT_DIR}/scripts/charger-controller.service" "${SERVICE_DIR}/"
systemctl daemon-reload
echo "  Installed: ${SERVICE_DIR}/charger-controller.service"

# Enable service
echo ""
read -p "Enable charger-controller service to start on boot? [y/N] " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    systemctl enable charger-controller.service
    echo "  Service enabled"
fi

echo ""
echo "========================================"
echo "  Installation Complete!"
echo "========================================"
echo ""
echo "Commands:"
echo "  Start service:   sudo systemctl start charger-controller"
echo "  Stop service:    sudo systemctl stop charger-controller"
echo "  View logs:       sudo journalctl -u charger-controller -f"
echo "  Manual run:      ChargerController --help"
echo ""
echo "CAN Setup:"
echo "  sudo setup_can.sh"
echo ""
