CC = gcc
AS = as
# ld = Linkerprogramm
LD = ld

CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-pie -Iinclude
ASFLAGS = --32
# -T sagt ld, dass es auf das Standard Linker-Skript verzichten soll und stattdessen linker.ld nutzen soll
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

OBJS = build/boot.o \
       build/kernel.o \
       build/vga.o \
       build/gdt.o \
       build/gdt_flush.o \
       build/pic.o \
	   build/pit.o \
       build/idt.o \
       build/isr.o

TARGET = build/minios.elf

all: $(TARGET)

build/boot.o: src/boot.S
	@mkdir -p build
	$(AS) $(ASFLAGS) $< -o $@

build/vga.o: src/vga.c include/vga.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

# -c sagt gcc, dass nach Schritt 3 aufgehört werden soll (1. Präprozessor, 2. Compile, 3. Assembler, 4. Linker NICHT, da manuell)
build/kernel.o: src/kernel.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/gdt.o: src/gdt.c include/gdt.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/gdt_flush.o: src/gdt_flush.S
	@mkdir -p build
	$(AS) $(ASFLAGS) $< -o $@

build/pic.o: src/pic.c include/pic.h include/io.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/pit.o: src/pit.c include/pit.h include/io.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/idt.o: src/idt.c include/idt.h include/pic.h include/pit.h include/io.h include/vga.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/isr.o: src/isr.S
	@mkdir -p build
	$(AS) $(ASFLAGS) $< -o $@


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


#  	Für das Booten und Vorbereiten für den Kernel, werden zunächst boot.S und kernel.c
# 	bis zum Assembler in eine Objektdate .o übersetzt. Das Linken passiert erst danach,
# 	weil ld nicht standardmäßig startet, sondern mit der linker.ld Datei.
# 	ld findet die boot.o Datei und setzt die .multiboot-Section wie in der linker.ld beschrieben an die ersten 12 Bytes,
# 	damit durch qemu-system-i386 -kernel der korrekte .multiboot Bootloader gefunden wird (die .multiboot Konstanten sagen QEMU, dass es seinen Bootloader nutzen soll).
# 	Normalerweise würde qemu nach einem Bootsektor suchen und dann den gefundenen Bootloader (z.B. GRUB)
# 	ausführen. Mit -kernel spart man sich den Weg, da sonst ein bootfähiges ISO-Image gebaut
# 	und GRUB installiert werden müsste. Stattdessen spielt QEMU durch -kernel selbst den Bootloader.