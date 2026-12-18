#include "pit.h"
#include "io.h"
#include "vga.h"

#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_BASE_FREQ 1193182

static volatile uint32_t ticks = 0;
static uint32_t timer_hz = 100;

static void print_uint(uint32_t n, uint8_t color) {
    if (n >= 10) {
        print_uint(n / 10, color);
    }
    terminal_putchar('0' + (n % 10), color);
}

void pit_init(uint32_t frequency) {
    if (frequency == 0) {
        frequency = 100;
    }
    timer_hz = frequency;

    uint32_t divisor = PIT_BASE_FREQ / frequency;

    /* Kanal 0, Low/High-Byte, Modus 3 (Rechteckwelle / Square Wave) */
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));
}

void pit_tick(void) {
    ticks++;

    /* Jede volle Sekunde einmal auf dem Bildschirm hochzählen */
    if (ticks % timer_hz == 0) {
        uint32_t seconds = ticks / timer_hz;
        uint8_t timer_color = vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        terminal_writestring("[PIT] Uptime: ", timer_color);
        print_uint(seconds, timer_color);
        terminal_writestring("s\n", timer_color);
    }
}

uint32_t pit_get_ticks(void) {
    return ticks;
}
