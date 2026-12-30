CROSS   ?= x86_64-elf-
CC      := $(CROSS)gcc
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy
 
ROOT  := ..
BUILD := $(ROOT)/build/kernel
ELF   := $(BUILD)/kernel.elf
BIN   := $(BUILD)/kernel.bin
 
CFLAGS := -std=gnu11 -O2 -g -Wall -Wextra
CFLAGS += -ffreestanding -fpie -fvisibility=hidden
CFLAGS += -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none
CFLAGS += -mno-red-zone -mgeneral-regs-only
CFLAGS += -I$(ROOT)/include -I$(ROOT)/arch/x86/boot
 
LDFLAGS := -nostdlib -pie --no-dynamic-linker -z max-page-size=0x1000
 
OBJS := $(BUILD)/entry.o $(BUILD)/kernel_main.o
 
.PHONY: all clean
all: $(BIN)
 
$(BUILD):
	mkdir -p $@
 
$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@
 
$(BUILD)/%.o: src/%.S | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@
 
$(ELF): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -T linker.ld -o $@ $(OBJS)
 
$(BIN): $(ELF)
	$(OBJCOPY) -O binary --set-section-flags .bss=alloc,load,contents $< $@
 
clean:
	rm -rf $(BUILD)
 
-include $(OBJS:.o=.d)