#include "pic.h"
#include "io.h"

#define PIC1_CMD 0x20 // Master-PIC Command Port (Nimmt Steuerbefehle entgegen). Hängt direkt am INTR-Pin der CPU und verwaltet IRQ 0 bis IRQ 7.
#define PIC1_DATA 0x21 // Master – Data Port Nimmt Parameter während der Initialisierung entgegen

#define PIC2_CMD 0xA0 // Slave-PIC – Command Port. Verwaltet IRQ 8 bis IRQ 15. Sein Ausgang hängt aber nicht direkt an der CPU, sondern ist auf dem Mainboard
#define PIC2_DATA 0xA1 // Slave – Data Port. Identisch zu 0x21

// PIC1_DATA und PIC2_DATA sind zwei Ports, hinter denen ein Zustandsautomat steckt und je nachdem,
// welcher Zustand in 0x21, bzw. 0xA1 gesetzt wird, wird zu einem anderen Register geroutet (ICW1-4)

void pic_remap(void) {
    
    //********** Konfiguration von Metadaten der PIC **********

    // Initialisierung starten (ICW1)
    // 0001 0001
    // 4tes Byte sagt dem Chip, dass eine komplette Neu-Initialisierung gestartet wird
    // 0tes Byte sagt dem Chip, dass am Ende der Sequenz, dass ICW4 benötigt wird, um den 8086-Modus einzustellen
    // Beide PICs (Master, Slave) werden also gleich konfiguriert.
    outb(PIC1_CMD, 0x11); io_wait();
    outb(PIC2_CMD, 0x11); io_wait();

    // ICW2 Vektor-Offset für die 15 Interrupt Requests (IRQ).
    // Der PIC belegt in der IDT die Plätze 32-47, deswegen wird für PIC1/2_DATA der Offset berechnet
    outb(PIC1_DATA, 0x20); io_wait();
    outb(PIC2_DATA, 0x28); io_wait();

    // ICW3 Master/Slave-Verdrahtung
    outb(PIC1_DATA, 0x04); io_wait(); // Sagt Master, dass an 0x04 (0000 0100) kein normales Gerät, sondern der Slave-PIC
    outb(PIC2_DATA, 0x02); io_wait(); // Sagt Slave, dass er an 0x02 (0000 0010) des Masters angeschlossen ist

    // ICW4 Schaltet den 8086/8088 Modus ein
    outb(PIC1_DATA, 0x01); io_wait();
    outb(PIC2_DATA, 0x01); io_wait();

    // OCW1 - Interrupt-Maske/IMR. 0 bedeutet hier = aktiv
    outb(PIC1_DATA, 0xFC); io_wait(); // Die letzten beiden Bits stehen auf 0, also aktiv. Bit 1=PS/2 Tastatur, Bit 0=PIT Timer
    outb(PIC2_DATA, 0xFF); io_wait(); // Bei PIC-2 alles ausgeschaltet
}

void pic_send_eoi(uint8_t irq) {
    // 0x20 ist der Befehlscode für die PIC, dass der Interrupt fertig ist.
    // Da Slave am Master hängt, werden immer bei einem Interrupt beide PICs blockiert,
    // da Master und Slave als eine Einheit auftreten. Es gibt schließlich auch nur einen CPU-Interrupt-Pin (INTR).
    // Das ist der Grund, warum entweder nur PIC1_CMD, oder immer beide PICs freigegeben werden müssen.
    if (irq >= 8) {
        outb(PIC2_CMD, 0x20);
    }
    outb(PIC1_CMD, 0x20);
}