CC = gcc
AS = as
# ld = Linkerprogramm
LD = ld

CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-pie -Iinclude
ASFLAGS = --32
# -T sagt ld, dass es auf das Standard Linker-Skript verzichten soll und stattdessen linker.ld nutzen soll
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

OBJS = build/boot.o build/kernel.o
TARGET = build/minios.elf

all: $(TARGET)

build/boot.o: src/boot.S
	@mkdir -p build
	$(AS) $(ASFLAGS) $< -o $@

# -c sagt gcc, dass nach Schritt 3 aufgehört werden soll (1. Präprozessor, 2. Compile, 3. Assembler, 4. Linker NICHT, da manuell)
build/kernel.o: src/kernel.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $@

# Es werden die OS-Dateien kompiliert und am Ende entsteht die minios.elf, welche das OS ist.
# qemu-system-i386 ist der QEMU-Emulator für 32 Bit x86 CPU-Architektur. Emuliert CPU, leeren RAM, GPU und BIOS
# -kernel: QEMU emuliert den Bootloader, sprich liest die ELF-Header der minios.elf
run: $(TARGET)
	qemu-system-i386 -kernel $(TARGET)

run-headless: $(TARGET)
	qemu-system-i386 -kernel $(TARGET) -curses

clean:
	rm -rf build/*