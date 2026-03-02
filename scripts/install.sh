#!/bin/bash
# CGMiner Simulator Installation Script

INSTALL_PREFIX="${INSTALL_PREFIX:-/mnt/antminer_root}"
BIN_DIR="$INSTALL_PREFIX/usr/bin"
CONFIG_DIR="$INSTALL_PREFIX/config"

echo "========================================"
echo "CGMiner Simulator Installation"
echo "========================================"

mkdir -p "$BIN_DIR" "$CONFIG_DIR"

cp build/cgminer-sim "$BIN_DIR/"
chmod 755 "$BIN_DIR/cgminer-sim"
echo "✅ Binary installed: $BIN_DIR/cgminer-sim"

cp configs/* "$CONFIG_DIR/" 2>/dev/null || true
chmod 644 "$CONFIG_DIR"/*
echo "✅ Configs installed: $CONFIG_DIR/"

if [ $(id -u) -eq 0 ]; then
    chown root:root "$BIN_DIR/cgminer-sim"
    echo "✅ Ownership set to root:root"
fi

echo "========================================"
echo "Installation Complete!"
echo "Run: $BIN_DIR/cgminer-sim -m 7"
echo "========================================"
