/* Multiboot-Konstanten */
.set ALIGN,    1<<0             /* Geladene Module an Page-Grenzen ausrichten */
.set MEMINFO,  1<<1             /* Memory-Map vom Bootloader anfordern */
.set FLAGS,    ALIGN | MEMINFO
.set MAGIC,    0x1BADB002       /* Die magische Zahl, nach der QEMU/GRUB sucht */
.set CHECKSUM, -(MAGIC + FLAGS) /* Prüfsumme: MAGIC + FLAGS + CHECKSUM muss 0 ergeben */

/* Eigene Sektion für den Header (wird per linker.ld ganz nach vorne geschoben) */
.section .multiboot
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM

/* 16 KB Stack im .bss-Segment reservieren */
.section .bss
.align 16
stack_bottom:
.skip 16384 /* 16 * 1024 Bytes */
stack_top:

/* Code-Sektion: Hier springt der Bootloader hin */
.section .text
.global _start
.type _start, @function
_start:
    /* 1. Stackpointer setzen (x86-Stack wächst von oben nach unten!) */
    mov $stack_top, %esp

    /* 2. Bootloader-Infos (cdecl-Konvention: Parameter rückwärts auf den Stack pushen) */
    push %ebx   /* Pointer auf die Multiboot-Info-Struktur */
    push %eax   /* Multiboot-Magic-Wert (0x2BADB002) zur Verifikation */

    /* 3. Ab in unseren C-Kernel */
    call kernel_main

    /* 4. Sicherheitsnetz: Falls kernel_main jemals zurückkehrt, CPU anhalten */
    cli
1:  hlt
    jmp 1b
    