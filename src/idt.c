#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "io.h"
#include "vga.h"

struct idt_entry {
    // base_low/base_high enthält die 32 Bit Adresse der Handler Funktion (isr0, irq1)
    uint16_t base_low;
    uint16_t sel; // Code-Segment-Selektor aus der GDT (0x08 = Kernel-Code-Segment Ring 0)
    uint8_t  always0; // Immer 0, ist von der Hardware so vorgegeben
    uint8_t  flags; // Sagt der CPU drei Dinge für 0x8E/1000 1110:
    // Bit 7 (1) = Present - Dieser Eintrag ist gültig/belegt
    // Bit 6-5 (00) = DPL (Descriptor Previledged Level) Ring 0 (Kernelmode)
    // Bit 3-0 (1110) = Die CPU soll beim Anspringen eines Interrupts kurz pausieren (cli-Effekt), damit kein zweiter Interrupt reingrätscht
    uint16_t base_high;
} __attribute__((packed));

struct idt_ptr {
    // Struct, um lidt-CPU-Register zu sagen, wie groß die GDT ist und wo sie im RAM losgeht
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

// 256 Plätze in der IDT sind vorgegeben durch die x86-Architektur
static struct idt_entry idt[256]; // Interrupt Descriptor Table; 0-31 CPU-Exceptions; 32-47 Hardware IRQsM; 48-255 Software Interrupts/Syscalls
static struct idt_ptr idtp;

// .global in as exportiert die Labels und extern importiert sie.
// extern sagt dem Compiler, dass die Funktion in einer anderen Objektdatei (.o) liegt,
// als Versprechen, dass der Linker die Platzhalter am Ende befüllt.
extern void isr0(void);
extern void isr13(void);
extern void isr14(void);
extern void irq0(void);
extern void irq1(void);

// US-QWERTY Scancode-Tabelle (Set 1, Make-Codes)
static const char scancode_ascii[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' '
};

static void print_uint(uint32_t n, uint8_t color) {
    if (n >= 10) {
        print_uint(n / 10, color);
    }
    terminal_putchar('0' + (n % 10), color);
}

static void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    // base z.B. 1011 1001 0101 0110
    idt[num].base_low  = base & 0xFFFF; // 0101 0110
    idt[num].sel       = sel;
    idt[num].always0   = 0;
    idt[num].flags     = flags;
    idt[num].base_high = (base >> 16) & 0xFFFF; // 1011 1001
}

void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base  = (uint32_t)&idt;

    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    // Mapping der Hardware-IRQs vom PIC Chip auf die Plätze der IDT, sowie Konfiguration der PIC.
    // Plätze werden von 0-7, 8-15 auf dem PIC auf 32-47 der IDT gelegt. 
    pic_remap();

    /* Exceptions registrieren in der IDT (Flags 0x8E = Kernelmode Code; 0x8E = Kernel-Code-Segment Ring 0 32-Bit Interrupt Gate) */
    idt_set_gate(0,  (uint32_t)isr0,  0x08, 0x8E);
    idt_set_gate(13, (uint32_t)isr13, 0x08, 0x8E);
    idt_set_gate(14, (uint32_t)isr14, 0x08, 0x8E);

    /* Hardware-IRQs registrieren */
    idt_set_gate(32, (uint32_t)irq0,  0x08, 0x8E);
    idt_set_gate(33, (uint32_t)irq1,  0x08, 0x8E);

    __asm__ __volatile__ ("lidt (%0)" : : "r"(&idtp));
    __asm__ __volatile__ ("sti"); // sti = Set Interrupt Flag. Beim Booten steht das Flag auf 0 und beim Aufbauen der IDT,
    // wird es durch den __asm__ __volatile__ ("sti"); Command auf 1 gesetzt. Das heißt, die CPU darf jetzt Hardware-Interrupts annehmen. 


    // Ein Interrupt wird ausgelöst durch z.B. einen Tastendruck. Wenn ich eine Taste drücke,
    // bekommt der PS/2-Controller ein Signal und meldet sich beim PIC.
    // Der PIC setzt den einzigen CPU Pin für Interrupts (INTR) unter Spannung.
    // Die CPU prüft, ob IF=1 (durch "sti" gesetzt). Wenn ja, fragt sie über den datenbus beim PIC,
    // Welche Nummer der PIC hat. Der PIC antwortet (dank pic_remap) mit 33.
    // Die CPU berechnet dann (fest im Silizium) die Adresse im RAM über das IDTR-Register,
    // welches auf die Adresse der DTR verweist. Im Eintrag von 33 ist dann die Adresse zu der Assembler Funktion irq1 hinterlegt,
    // da der Eintrag in der idt_init-Funktion ja angelegt wurde. idt_set_gate(33, (uint32_t)irq1,  0x08, 0x8E);
    // Die irq1 sichert dann die Register in der CPU, führt irq_handler aus und legt die gesicherten Register anschließend wieder in die CPU-Register.

    // Für CPU-Exceptions (isr_handler) sind die Exceptions fest in der CPU verdrahtet,
    // sprich teilen durch 0 wird in der CPU schon zu einer Exception führen.
    // CPU-Exceptions müssen auch nicht scharf geschaltet werden durch __asm__ __volatile__ ("sti");,
    // sprich sie gelten sofort schon beim Booten, da sie fest im Silizium stecken.
}

void isr_handler(struct registers* regs) {
    uint8_t err_color = vga_entry_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    terminal_writestring("\n[CPU EXCEPTION] Vector: ", err_color);
    print_uint(regs->int_no, err_color);
    terminal_writestring(" -> System halted.\n", err_color);

    //  "Kernel Panic" / Bluescreen. cli=weitere Interrupts werden deaktiviert, hlt pausiert den Kernel,
    // sodass das Programm feststeckt.
    while (1) {
        __asm__ __volatile__ ("cli; hlt");
    }
}

void irq_handler(struct registers* regs) {  
    /* IRQ 0 = Vektor 32 (PIT System-Timer) */
    if (regs->int_no == 32) {
        pit_tick();
    }

    /* IRQ 1 = Vektor 33 (PS/2 Tastatur) */
    if (regs->int_no == 33) {
        uint8_t scancode = inb(0x60); // 0x60 ist der Daten-Port des PS/2-Tastatur-Controllers
        if (!(scancode & 0b10000000) && scancode < sizeof(scancode_ascii)) {
            // Die PS/2-Tastatur schickt zwei Interrupts pro Tastendruck (irq_handler wird zweimal pro Tastendruck ausgeführt)
            // Beim Drücken ist scancode z.B. (0001 1110 & 1000 000) = 0, also false.
            // Beim Drücken wird das Zeichen also geprintet. Beim loslassen wird scancode 1001 1110 gesendet. Dann ist Ergebnis = 1, also true.
            char c = scancode_ascii[scancode];
            if (c) {
                terminal_putchar(c, vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK));
            }
        }
    }

    pic_send_eoi(regs->int_no - 32); // Register wieder für PIC zurücksetzen (-32)
}
