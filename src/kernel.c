#include <stdint.h>
#include <stddef.h>

#include "../include/vga.h"
#include "../include/gdt.h"
#include "../include/idt.h"
#include "../include/pit.h"


/* Einstiegspunkt aus boot.S */
void kernel_main(uint32_t magic, uint32_t mbi_addr) {
    (void)mbi_addr; /* Später in Modul 4 für die RAM-Größe */

    uint8_t default_color = vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    uint8_t success_color = vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);

    terminal_clear(default_color);
    // terminal_set_cursor(10, 10);
    terminal_writestring("Mini-OS Kernel v0.1 booted successfully!\n", success_color);

    /* Prüfen, ob der Bootloader wirklich Multiboot-konform gestartet hat */
    if (magic == 0x2BADB002) {
        terminal_writestring("[OK] Multiboot magic verified (0x2BADB002).\n", default_color);
    } else {
        terminal_writestring("[ERR] Invalid bootloader magic!\n", default_color);
    }

    gdt_init();
    terminal_writestring("[OK] GDT initialized (Flat Memory Model, Ring 0/3).\n", default_color);

    idt_init();
    pit_init(100);
    terminal_writestring("[OK] IDT, PIC & PIT (100 Hz) initialized.\n", default_color);

    extern uint32_t kernel_end;
    // kernel_end liegt z.B. auf Adresse 0x104002 => +0xFFF = 105001. Dann & ~0xFFF in
    uint32_t bitmap_location = ((uint32_t)&kernel_end + 0xFFF) & ~0xFFF; // 0xFFF = 4095. Die Bitmap wird direkt hinter dem Kernel im RAM abgelegt, an der nächsten glatten 4096 teilbaren Stelle.

    pmm_init(16384, bitmap_location); // 16384 KB ist der RAM insgesamt groß
    pmm_mark_region_free(0x100000, 15 * 1024 * 1024); // Alles ab 1 MB freigeben (sprich alles nach dem Kernelbereich darf genutzt werden. 15 * 1024 * 1024 = Anzahl Bytes)
    pmm_mark_region_used(0x100000, (bitmap_location - 0x100000) + 4096); // Kernel + Bitmap schützen


    /* Endlosschleife, damit der Kernel aktiv bleibt */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}