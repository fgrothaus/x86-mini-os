#include <stdint.h>
#include <stddef.h>

/* VGA-Textmodus Konstanten */
#define VGA_ADDRESS 0xB8000
#define VGA_WIDTH   80
#define VGA_HEIGHT  25

/* Farben (0 = Schwarz, 2 = Grün, 15 = Weiß) */
#define VGA_COLOR_BLACK 0
#define VGA_COLOR_GREEN 2
#define VGA_COLOR_WHITE 15

static uint16_t* const vga_buffer = (uint16_t*)VGA_ADDRESS;
static size_t terminal_row = 0;
static size_t terminal_col = 0;

static inline uint8_t vga_entry_color(uint8_t fg, uint8_t bg) {
    return fg | (bg << 4);
}

static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
    return (uint16_t)uc | ((uint16_t)color << 8);
}

void terminal_clear(uint8_t color) {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = vga_entry(' ', color);
        }
    }
    terminal_row = 0;
    terminal_col = 0;
}

void terminal_putchar(char c, uint8_t color) {
    if (c == '\n') {
        terminal_col = 0;
        terminal_row++;
        return;
    }
    vga_buffer[terminal_row * VGA_WIDTH + terminal_col] = vga_entry(c, color);
    if (++terminal_col == VGA_WIDTH) {
        terminal_col = 0;
        terminal_row++;
    }
}

void terminal_writestring(const char* str, uint8_t color) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        terminal_putchar(str[i], color);
    }
}

/* Einstiegspunkt aus boot.S */
void kernel_main(uint32_t magic, uint32_t mbi_addr) {
    (void)mbi_addr; /* Nutzen wir später in Modul 4 für die RAM-Größe */

    uint8_t default_color = vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    uint8_t success_color = vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);

    terminal_clear(default_color);
    terminal_writestring("Mini-OS Kernel v0.1 booted successfully!\n", success_color);

    /* Prüfen, ob der Bootloader wirklich Multiboot-konform gestartet hat */
    if (magic == 0x2BADB002) {
        terminal_writestring("[OK] Multiboot magic verified (0x2BADB002).\n", default_color);
    } else {
        terminal_writestring("[ERR] Invalid bootloader magic!\n", default_color);
    }

    /* Endlosschleife, damit der Kernel aktiv bleibt */
    while (1) {
        __asm__ __volatile__("hlt");
    }
}