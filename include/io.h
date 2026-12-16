#ifndef IO_H
#define IO_H

#include <stdint.h>

// inline ersetzt den Funktionsaufruf durch den direkten Assembler Befehl. Also outb/inb.
// Ohne inline müsste die CPU für jeden einzelnen Portzugriff einen Stack-Frame aufbauen
// __asm__ __volatile__ (
//     "outb %0, %1"          // 1. Assembler-Template (mit Platzhaltern)
//     :                      // 2. Output-Operanden (hier leer)
//     : "a"(val), "Nd"(port) // 3. Input-Operanden (C-Werte -> Register)
//                            // 4. Clobber-Liste (optional, hier weggelassen)
// );
static inline void outb(uint16_t port, uint8_t val) {
    // Schreibt C-Wert (val) in das %al-Register und schickt den val aus dem %al-Register über den I/O-Bus an den angegebenen Port des Mainboard-Chips
    __asm__ __volatile__ ("outb %0, %1" : : "a"(val), "Nd"(port)); // Nd(port) heißt, wenn Port zwischen 0-255 ist, wird N genutzt, sonst d
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    // inb lädt den Wert von port aus dem Mainboard-Chip Register in das CPU-Regsiter %al und kopiert den Wert davon (z.B. ein Buchstabe von der Tastatur) 
    __asm__ __volatile__ ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret; // Laut der 32-Bit-x86-Calling-Convention (cdecl) werden Rückgabewerte niemals über den Stack zurückgegeben,
    // sondern immer in %eax (bzw. %al bei 8 Bit, %ax bei 16 Bit). Der Aufrufer schaut also immer in %eax nach dem Rückgabewert und nicht auf dem Stack
}

static inline void io_wait(void) {
    outb(0x80, 0); // Kurzer delay, weil CPU schneller sein kann, als alte Legacy Mainboard-Chips, die für einen Cycle zu lange brauchen könnten.
    // Port 0x80 ist der alte BIOS-POST-Diagnoseport (dort haben früher Steckkarten auf dem Mainboard zweistellige Hex-Fehlercodes beim Booten angezeigt).
    // Nach dem Booten hängt an diesem Port keine aktive Systemhardware mehr. Eine 0 dorthin zu schreiben ist also wie ein Schreibzugriff ins Leere.
}

#endif