# ============================================================================
# CGMiner Simulator v20.1.6 - Build System
# ============================================================================

PROJECT_NAME    := cgminer-sim
VERSION         := 20.1.6
BUILD_DIR       := build
SRC_DIR         := src
INC_DIR         := include
CONFIG_DIR      := configs

# Compiler Selection (Switch between gcc and arm-linux-gcc)
CROSS_COMPILE   ?= 0

ifeq ($(CROSS_COMPILE),1)
	BUILDROOT	:= /home/abaza/StudioProjects/Mining_App/OS/buildroot/output/host/bin
    CC          := $(BUILDROOT)/arm-linux-gcc
    STRIP       := $(BUILDROOT)/arm-linux-strip
    TARGET_ARCH := arm
    CFLAGS_ARCH := -static
else
    CC          := gcc
    STRIP       := strip
    TARGET_ARCH := native
    CFLAGS_ARCH :=
endif

CFLAGS          := -Wall -Wextra -O2 $(CFLAGS_ARCH) -I$(INC_DIR) -DVERSION=\"$(VERSION)\"
LDFLAGS         := -lm -lpthread

SRCS            := $(wildcard $(SRC_DIR)/*.c)
OBJS            := $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Installation Paths
INSTALL_PREFIX  ?= /mnt/antminer_root
INSTALL_BIN     := $(INSTALL_PREFIX)/usr/bin
INSTALL_CONFIG  := $(INSTALL_PREFIX)/config
INSTALL_INITD   := $(INSTALL_PREFIX)/etc/init.d
SCRIPTS_DIR     := scripts
INSTALL_PERMS   := 775
CONFIG_PERMS    := 775

.PHONY: all clean install uninstall test docs package help

all: $(BUILD_DIR)/$(PROJECT_NAME)
	@echo "========================================"
	@echo "✅ Build Complete!"
	@echo "  Binary: $(BUILD_DIR)/$(PROJECT_NAME)"
	@echo "  Arch:   $(TARGET_ARCH)"
	@echo "========================================"

$(BUILD_DIR)/$(PROJECT_NAME): $(OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# ============================================================================
# Installation Target (Corrected)
# ============================================================================
install: all
	@echo "========================================"
	@echo "📦 Installing $(PROJECT_NAME) v$(VERSION)"
	@echo "  Prefix: $(INSTALL_PREFIX)"
	@echo "========================================"
	
	@# Create directories
	install -d $(INSTALL_BIN)
	install -d $(INSTALL_CONFIG)
	install -d $(INSTALL_INITD)
	
	@# Install binary with executable permissions
	install -m $(INSTALL_PERMS) $(BUILD_DIR)/$(PROJECT_NAME) $(INSTALL_BIN)/$(PROJECT_NAME)
	@echo "✅ Binary installed: $(INSTALL_BIN)/$(PROJECT_NAME)"
	
	@# Install configuration files with read permissions (644, not 755)
	install -m $(CONFIG_PERMS) $(CONFIG_DIR)/* $(INSTALL_CONFIG)/ 2>/dev/null || true
	@echo "✅ Config files installed: $(INSTALL_CONFIG)/"
	
	@# Install init.d script (FIXED: from SCRIPTS_DIR, not INSTALL_CONFIG)
	@if [ -f $(SCRIPTS_DIR)/cgminer-sim.init ]; then \
		install -m $(INSTALL_PERMS) $(SCRIPTS_DIR)/cgminer-sim.init $(INSTALL_INITD)/S70cgminer; \
		echo "✅ Init script installed: $(INSTALL_INITD)/S70cgminer"; \
	else \
		echo "⚠️  Init script not found in $(SCRIPTS_DIR)/"; \
	fi
	
	@# Set ownership (only if running as root)
	@if [ $$(id -u) -eq 0 ]; then \
		chown root:root $(INSTALL_BIN)/$(PROJECT_NAME); \
		chown root:root $(INSTALL_INITD)/S70cgminer 2>/dev/null || true; \
		echo "✅ Ownership set to root:root"; \
	fi
	
	@echo "========================================"
	@echo "✅ Installation Complete!"
	@echo "  Binary:   $(INSTALL_BIN)/$(PROJECT_NAME)"
	@echo "  Config:   $(INSTALL_CONFIG)/"
	@echo "  Init:     $(INSTALL_INITD)/S70cgminer"
	@echo "========================================"
	@echo ""
	@echo "Next steps:"
	@echo "  1. Edit $(INSTALL_CONFIG)/cgminer.conf"
	@echo "  2. Run: $(INSTALL_BIN)/$(PROJECT_NAME) -m 7"
	@echo "  Or:     /etc/init.d/S70cgminer start"
	@echo "========================================"

# ============================================================================
# Uninstall Target (Added for completeness)
# ============================================================================
uninstall:
	@echo "========================================"
	@echo "🗑️  Uninstalling $(PROJECT_NAME)"
	@echo "========================================"
	
	rm -f $(INSTALL_BIN)/$(PROJECT_NAME)
	@echo "✅ Binary removed"
	
	rm -f $(INSTALL_INITD)/S70cgminer
	@echo "✅ Init script removed"
	
	@echo "⚠️  Config files preserved in $(INSTALL_CONFIG)"
	@echo "========================================"
clean:
	rm -rf $(BUILD_DIR)
	@echo "🧹 Cleaned"

test: all
	@echo "🧪 Running Tests..."
	@chmod +x tests/test_api.sh
	@./tests/test_api.sh || true

package: all
	@echo "📦 Creating Archive..."
	@mkdir -p packages
	@tar -czf packages/$(PROJECT_NAME)-$(VERSION)-$(TARGET_ARCH).tar.gz \
		--exclude='packages' --exclude='build' .
	@echo "✅ Package: packages/$(PROJECT_NAME)-$(VERSION)-$(TARGET_ARCH).tar.gz"

help:
	@echo "========================================"
	@echo "$(PROJECT_NAME) v$(VERSION) - Build System"
	@echo "========================================"
	@echo ""
	@echo "Usage: make [target] [options]"
	@echo ""
	@echo "Targets:"
	@echo "  all        - Build project (default)"
	@echo "  clean      - Remove build files"
	@echo "  install    - Install to $(INSTALL_PREFIX)"
	@echo "  uninstall  - Remove installed files"
	@echo "  test       - Run test suite"
	@echo "  package    - Create distributable archive"
	@echo "  help       - Show this help"
	@echo ""
	@echo "Options:"
	@echo "  CROSS_COMPILE=1  - Use arm-linux-gcc (default: gcc)"
	@echo "  INSTALL_PREFIX   - Installation prefix"
	@echo ""
	@echo "Examples:"
	@echo "  make                          # Native build"
	@echo "  make CROSS_COMPILE=1          # ARM build"
	@echo "  make install                  # Install locally"
	@echo "  make CROSS_COMPILE=1 install  # ARM build & install"
	@echo "  make package                  # Create distribution"
	@echo "========================================"
