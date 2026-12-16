#include "gdt.h"

#define GDT_ENTRIES 5

// static = private auf Dateiebene. In Funktionen = behalte Wert im Speicher über alle Funktionsaufrufe hinweg, statt vom Stack gelöscht zu werden.
static struct gdt_entry gdt_entries[GDT_ENTRIES];
static struct gdt_ptr   gdt_pointer;

extern void gdt_flush(struct gdt_ptr *gdt_ptr_addr); // extern bedeutet, die Funktion besteht schon in einer anderen Objektdatei und der Linker soll sie später zusammenführen

static void gdt_set_gate(int num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    
    // Ein Eintrag in der GDT muss immer genau 64 Bit (8 Byte) groß sein und besteht aus Base (32 Bit), Limit (24 Bit, von denen nur 20 gebraucht werden), Rechten für ein Segment (8 Bit).
    // Die gesamte GDT ist 40 Byte (4 + 3 + 1) groß. 

    // *******************************************************************************************************************************************
    // Ein GDT-Entry besteht aus Base, Limit und Access.
    // Die GDT existierte bereits für Intels 16-Bit-Protected Mode CPU-Architektur und Diese erwartete folgende Reihefolge:
    // limit (16 Bit), base (24 Bit), access (8 Bit) = 48 Bit / 8 = 6 Byte, exakt in der Reihenfolge,
    // da die CPU-Schaltung so verdrahtet war.
    // Mit dem neuen 32 Bit-System hat Intel auf der CPU andere Schaltungen, die für base 32 Bit und für limit 20 Bit vorsehen.
    // Sprich die CPU kann mehr RAM Adressen ansprechen und benötigt dementsprechend mehr Bits für die Adressierung.
    // Da Intel noch reserve Bytes zur Zeit des 16-Bit-Protected Mode-Systems, konnten granularity und base_high einfach hinten angehangen werden.
    // Das ist der Grund für die Zerstückelung. Die 32-Bit Architektur musste abwärtskompatibel sein,
    // da die GDT auf die 16 Bit-Protected Mode Architektur ausgelegt ist.
    // *******************************************************************************************************************************************

    // *******************************************************************************************************************************************
    // In der 32 Bit-Protected Architektur, werden Steuerbefehle benötigt, die über den Parameter gran kommen.
    // Das letzte Nibble ist dafür relevant.
    // Bit 4 = AVL -> Für Custom
    // Bit 5 = L -> 1=64 Bit-Long-Mode, 0=32 Bit-Long-Mode
    // Bit 6 = D/B -> 32 Bit-Protected-Mode: 1=32-Bit-Segment, 0=16-Bit-Segment
    // Bit 7 = G -> Granularity (Multiplikator für Segment): 0=CPU Multipliziert 20 Bit-Limit mit 1 Byte, 1=CPU Multipliziert 20 Bit-Limit mit 4096 Bytes
    // *******************************************************************************************************************************************


    // Base ist die Startadresse im RAM, ab der ein Segment beginnt.
    // Base ist 32 Bit groß, weil damit jede einzelne Adresse im RAM abbildbar sein muss.
    gdt_entries[num].base_low = (base & 0xFFFF);
    gdt_entries[num].base_middle = (base >> 16) & 0xFF;
    gdt_entries[num].base_high = (base >> 24) & 0xFF;

    // Limit ist der maximale Abstand ab Base, bis zu dem das Segment reicht.
    // Limit ist genau 24 Bit groß (limit_low + granularity), wobei von granularity nur 4 Bit benötigt werden (die anderen 4 Bit kommen aus gran).
    // Mit 20 Bit kann man die Adresse jeder einzelnen Page abbilden.
    // Das Limit wird wie folgt aufgebaut: limit_low + granularity, wobei granularities zweites nibble zu limit gehört und der Rest die Steuerbefehle aus gran sind.
    gdt_entries[num].limit_low = (limit & 0xFFFF); // 1111111111111111
    gdt_entries[num].granularity = (limit >> 16) & 0x0F; // 00001111 Granularity bekommt das fünfte Nibble von Limit für 32-Bit Protected

    gdt_entries[num].granularity |= (gran & 0xF0); // gran=0xCF=0b11001111 => 00001111 | 11000000 => 11001111
    gdt_entries[num].access = access;

    // Die CPU benötigt für einen Vergleich von Base 32Bit und Limit 20Bit aber zwei 32Bit-Zahlen,
    // deswegen wird für Limit FFF angehangen am Ende, sodass man auf32 Bit kommt. Die letzten drei Nibble werden nicht interpretiert,
    // da für die Paging Logik nur die ersten fünf Nibble relevant sind.
  }


void gdt_init(void) {
    gdt_pointer.limit = (sizeof(struct gdt_entry) * GDT_ENTRIES) - 1; // Ein GDT-Entry = 8 Byte => 8 * 5 = 40 Byte - 1 = 39 Byte
    gdt_pointer.base = (uint32_t)&gdt_entries;

    // 0x00: Null-Deskriptor
    gdt_set_gate(0, 0, 0, 0, 0);

    // Ring 0
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF); // 0x9A = Nur Kernel (Ring 0), Code ausführen & lesen
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF); // 0x92 = Nur Kernel (Ring 0), Daten lesen & schreiben

    // Ring 3
    gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF); // 0xFA = User (Ring 3), Code ausführen & lesen
    gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF); // 0xF2 = User (Ring 3), Daten lesen & schreiben

    // Tabelle in die CPU laden und Segmentregister aktualisieren
    gdt_flush(&gdt_pointer);
}