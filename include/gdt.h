#ifndef GDT_H
#define GDT_H

#include <stdint.h>

// Die CPU erwartet ein lückenloses 8 Byte großes GDT. Deswegen darf kein Padding drin sein und alle Daten müssen hintereinander liegen.
struct gdt_entry {
    uint16_t limit_low; // Gesamt 20 Bit: limit_low + granularity = 16 + 4 = 20 Bit
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity; // unteres Nibble gehört zu limit.
    uint8_t base_high;
}__attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
}__attribute__((packed)); // Attribute sagt dem Compiler, dass er kein Struct Padding einfügen soll.
// Eigentlich würde zwischen jedem Wert noch bis 8 Byte aufgefüllt werden. Sprich limit=2Byte, 2BytePadding, base=4Byte

void gdt_init(void);

#endif