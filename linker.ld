/* 0x0010000C = _start */
ENTRY(_start)

SECTIONS {

    /* ld rechnet von Adresse 1M selbst die Adressen von text, rodata, etc. aus.
    und geht dabei von . weiter zu z.B. text. also .text
    ALIGN(4K) heißt, ld rundet auf die nächste 4096 Bytes auf 
    
    Program Headers:
        Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
        LOAD           0x001000 0x00100000 0x00100000 0x0030c 0x0030c R E 0x1000
        LOAD           0x001000 0x00101000 0x00101000 0x00000 0x04008 RW  0x1000
        GNU_STACK      0x000000 0x00000000 0x00000000 0x00000 0x00000 RW  0x10

    Section to Segment mapping:
        Segment Sections...
        00     .text .rodata.str1.4 .eh_frame 
        01     .bss 
        02
    
    */

    /* Kernel startet bei 1 MB physischer Adresse 0x00100000 */
    /* Es wird Standardmäßig bei 1MB angefangen, weil das erste MB für Hardware und BIOS-Bereiche reserviert ist */
    . = 1M;

    /* Der Multiboot-Header MUSS ganz am Anfang der Datei liegen (innerhalb der ersten 8 KB)
    Multiboot benötigt 12 Bytes, deswegen fangen .text und der Rest bei _start an Adresse 0x0010000C an */
    .text BLOCK(4K) : ALIGN(4K) {
        *(.multiboot)
        *(.text)
    }

    /* Read-only Daten (z. B. unsere String-Literale) */
    .rodata BLOCK(4K) : ALIGN(4K) {
        *(.rodata)
    }

    /* Initialisierte globale/statische Variablen */
    .data BLOCK(4K) : ALIGN(4K) {
        *(.data)
    }

    /* Uninitialisierte Variablen & unser Kernel-Stack */
    .bss BLOCK(4K) : ALIGN(4K) {
        *(COMMON)
        *(.bss)
    }

    _kernel_end = .;
}