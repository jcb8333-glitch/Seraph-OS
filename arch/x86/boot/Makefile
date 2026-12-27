# Toolchain
CC := x86_64-w64-mingw32-gcc
LD := x86_64-w64-mingw32-ld

# Directories
ROOT := ../../..
INCLUDE := $(ROOT)/include
BUILD := $(ROOT)/build/boot

# Output
TARGET := $(BUILD)/BOOTX64.EFI

# Compiler flags
CFLAGS := -std=gnu11
CFLAGS += -ffreestanding
CFLAGS += -fno-stack-protector
CFLAGS += -fno-builtin
CFLAGS += -mno-red-zone
CFLAGS += -Wall -Wextra
CFLAGS += -I$(INCLUDE)

# Linker flags
LDFLAGS := -nostdlib
LDFLAGS += -Wl,--subsystem,10
LDFLAGS += -Wl,-e,boot_main

# Sources
SOURCES := \
	boot_main.c \
	gop.c \
	log.c \
	memory.c \
	kaslr.c \
	acpi.c \
	$(INCLUDE)/libc/string.c

# Objects
OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(notdir $(SOURCES)))

.PHONY: all clean

all: $(TARGET)

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/string.o: $(INCLUDE)/libc/string.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) -lgcc

clean:
	rm -rf $(BUILD)