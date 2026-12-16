/* Multiboot-Konstanten */
.set ALIGN,    1<<0             /* Geladene Module an Page-Grenzen ausrichten */
.set MEMINFO,  1<<1             /* Memory-Map vom Bootloader anfordern */
.set FLAGS,    ALIGN | MEMINFO  /* FLAGS sind für QEMU als Signalcode für Konfiguration */
.set MAGIC,    0x1BADB002       /* Magic-Number, nach der QEMU (GRUB) sucht */
.set CHECKSUM, -(MAGIC + FLAGS) /* Prüfsumme muss 0 ergeben */

/* Eigene Sektion für den Header (wird per linker.ld ganz nach vorne geschoben) */
/* Die folgenden Assembler Direktiven nach .section werden vom Linker der Sektion zugeordnet und auf ALIGN(4K) aufgerundet, bis .bss anfängt. */
.section .multiboot
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM

/* 16 KB Stack im .bss-Segment reservieren */
.section .bss
.align 16 /* .align sagt as, dass der Stack z.b. statt ab Adresse 13, erst an Adresse 16 angelegt werden soll */
stack_bottom:
.skip 16384 /* 16 * 1024 Bytes 16KB Stackspeicher reservieren */
stack_top:

/* Code-Sektion: Hier springt der Bootloader hin */
.section .text
.global _start
.type _start, @function
_start:

    /*  1. Stackpointer setzen (x86-Stack wächst von oben nach unten!)
        %esp zeigt immer auf das oberste Element des aktuellen Stacks
     */
    mov $stack_top, %esp

    /* 2. Bootloader-Infos (cdecl-Konvention: Parameter rückwärts auf den Stack pushen) */
    push %ebx   /* Pointer auf die Multiboot-Info-Struktur (wie viel RAM verbaut, Memory-Map, usw.) */
    push %eax   /* Multiboot-Magic-Wert (0x2BADB002) beweist, dass wirklich ein Multiboot-Bootloader den Kernel gestartet hat */

    /* 3. Zum C-Kernel wechseln */
    call kernel_main

    /* 4. Sicherheitsnetz: Falls kernel_main jemals zurückkehrt, CPU anhalten */
    cli
1:  hlt
    jmp 1b
    