#include "../include/vga.h"

// VGA () Konstanten
#define VGA_ADDRESS 0xB8000 // Startadresse oben Links des Terminals. Die GPU rendert von dieser Adresse aus.
#define VGA_WIDTH   80
#define VGA_HEIGHT  25

static uint16_t* const vga_buffer = (uint16_t*)VGA_ADDRESS; // 2000 Buffer (VGA = Video Graphics Array)
static size_t terminal_row = 0;
static size_t terminal_col = 0;

uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    // fg = foreground color (untere Bits), bg = background color (obere Bits)
    // Es gibt 16 Farben insgesamt
    return fg | (bg << 4);
}

static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
    // Zeichen für die GPU vorbereiten. Es wird ColorLeerzeichen an die GPU übergeben (Leerzeichen = ASCII 32, 0x20, 0b00110010)
    // Also 00001111 00110010. Die GPU rendert daraus dann das Zeichen (Leerzeichen) in fg 1111, bg 0000.
    return (uint16_t)uc | ((uint16_t)color << 8);
}

void terminal_clear(uint8_t color) {
    // Die Daten kann man sich zwar als Koordinatensystem vorstellen, aber im RAM liegt einfach nur ein 80x25, sprich 2000 langer Block
    // Jedes x (horizontal) geht in der loop 1 Feld (2 Bytes) weiter und jedes y exakt 80 Felder (160 Bytes).
    // Die GPU macht nichts anderes, als den gesamten Monitor von Links oben, nach rechts unten zu scannen und Zeile für Zeile in 60 fps (16,67ms)
    // den gesamten Monitor zu rendern. Wenn sich was im Buffer ändert, rendert die GPU das.
    // Wenn die GPU bei m rechten Bildschirmrand (x-Achse) angekommen ist, löst die GPU einen Horizontal Sync aus und geht eine Zeile tiefer
    // Wenn die GPU rechts unten, bzw. bei Array 2000, löst die GPU einen Vertical Sync aus und fängt wieder oben links an.
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = vga_entry(' ', color); // Immer * VGA_WIDTH rechnen, damit immer 80 Felder weiter (an Zeilenanfang von der nächstes Zeile) gesprungen wird
        }
    }

    // Cursor wieder auf 0 setzen, damit wieder oben links angefangen wird
    terminal_row = 0; // y
    terminal_col = 0; // x
}

void terminal_putchar(char c, uint8_t color) {
    
    if (terminal_row >= VGA_HEIGHT) {
        return;
    }

    if (c == '\n') {
        terminal_col = 0; // Cursor an Anfang x
        terminal_row++; // Eine Row tiefer y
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

// void terminal_set_cursor(size_t x, size_t y) {
//     if (x < VGA_WIDTH && y < VGA_HEIGHT) {
//         terminal_col = x;
//         terminal_row = y;
//     }
// }