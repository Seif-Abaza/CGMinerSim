#!/bin/bash
# CGMiner Simulator Uninstallation Script

INSTALL_PREFIX="${INSTALL_PREFIX:-/mnt/antminer_root}"
BIN_DIR="$INSTALL_PREFIX/usr/bin"
CONFIG_DIR="$INSTALL_PREFIX/config"

echo "========================================"
echo "🗑️  CGMiner Simulator Uninstallation"
echo "========================================"

rm -f "$BIN_DIR/cgminer-sim"
echo "✅ Binary removed"

echo "⚠️  Config files preserved in $CONFIG_DIR"
echo "========================================"
