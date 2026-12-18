#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "io.h"
#include "vga.h"

struct idt_entry {
    uint16_t base_low;
    uint16_t sel;
    uint8_t  always0;
    uint8_t  flags;
    uint16_t base_high;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtp;

extern void isr0(void);
extern void isr13(void);
extern void isr14(void);
extern void irq0(void);
extern void irq1(void);

/* US-QWERTY Scancode-Tabelle (Set 1, Make-Codes) */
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
    idt[num].base_low  = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].sel       = sel;
    idt[num].always0   = 0;
    idt[num].flags     = flags;
}

void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base  = (uint32_t)&idt;

    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    pic_remap();

    /* Exceptions registrieren (Flags 0x8E = Present, Ring 0, 32-Bit Interrupt Gate) */
    idt_set_gate(0,  (uint32_t)isr0,  0x08, 0x8E);
    idt_set_gate(13, (uint32_t)isr13, 0x08, 0x8E);
    idt_set_gate(14, (uint32_t)isr14, 0x08, 0x8E);

    /* Hardware-IRQs registrieren */
    idt_set_gate(32, (uint32_t)irq0,  0x08, 0x8E);
    idt_set_gate(33, (uint32_t)irq1,  0x08, 0x8E);

    __asm__ __volatile__ ("lidt (%0)" : : "r"(&idtp));
    __asm__ __volatile__ ("sti");
}

void isr_handler(struct registers* regs) {
    uint8_t err_color = vga_entry_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    terminal_writestring("\n[CPU EXCEPTION] Vector: ", err_color);
    print_uint(regs->int_no, err_color);
    terminal_writestring(" -> System halted.\n", err_color);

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
        uint8_t scancode = inb(0x60);
        if (!(scancode & 0x80) && scancode < sizeof(scancode_ascii)) {
            char c = scancode_ascii[scancode];
            if (c) {
                terminal_putchar(c, vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK));
            }
        }
    }

    pic_send_eoi(regs->int_no - 32);
}
