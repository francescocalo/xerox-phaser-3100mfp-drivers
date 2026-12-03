# Makefile for Xerox Phaser 3100MFP CUPS Filter (rastertosag-gdi)
# Works on macOS (Apple Silicon / Intel) and Linux (x86_64 / ARM64 / ARMv7)

CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra
SRC      = src/rastertosag-gdi.c
UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
  TARGET     = macos/filter/rastertosag-gdi
  ARCH_FLAGS = -arch arm64 -arch x86_64
else
  TARGET     = linux/filter/rastertosag-gdi
  ARCH_FLAGS =
endif

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(SRC)
	@mkdir -p $(dir $(TARGET))
	$(CC) $(CFLAGS) $(ARCH_FLAGS) $(SRC) -o $(TARGET)
ifeq ($(UNAME_S),Darwin)
	codesign -s - --force $(TARGET)
endif

install: all
ifeq ($(UNAME_S),Darwin)
	./macos/install.sh
else
	./linux/install.sh
endif

uninstall:
ifeq ($(UNAME_S),Darwin)
	./macos/uninstall.sh
else
	./linux/uninstall.sh
endif

clean:
	rm -f linux/filter/rastertosag-gdi
	@rmdir linux/filter 2>/dev/null || true
