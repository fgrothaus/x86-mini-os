.section .text
.global gdt_flush
.type gdt_flush, @function
gdt_flush:
    /* Argument (Adresse von gdt_pointer) vom Stack holen (%esp = Stackpointer, %eax = ) */
    /*  mov = Kopieren, Klammern um %esp () sind wie Dereferenzieren eines Pointers in C
        Also ist 4(%esp) analog zu *(esp + 4) -> Die CPU nimmt %esp und rechnet 4 drauf und schaut nach,
        was an dieser RAM-Adresse liegt. Im RAM liegt die Startadresse von gdt_pointer aus C,
        die übergeben wurde (gdt_flush((uint32_t)&gdt_pointer);)
        Diese Zahl wird in das Register %eax kopiert.
     */
    mov 4(%esp), %eax

    /*  lgdt ist ein fest verdrahteter CPU-Befehl, der die sechs Bytes (48 Bit)
        meines gdt_ptr Structs in das 48 Bit CPU-Register (GDTR) direkt auf dem Prozessor Chip kopiert */
        lgdt (%eax) /* Wieder (), weil nur %eax die Adresse von eax selbst übergeben würde. mit () dereferenziert die Adresse von mov reinkopiert wurde
    */

    /* Daten-Segmentregister auf Offset 0x10 (Eintrag 2 = Kernel Data) setzen */
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    /* Code-Segment (%cs) lässt sich NUR per Far-Jump auf Offset 0x08 (Kernel Code) neu laden */
    ljmp $0x08, $.flush_done

.flush_done:
    ret /* durch ret wird die Rücksprungadresse am Ende vom Stack runtergezogen und der esp wandert wieder um 4 Byte nach oben auf die vorherige Adresse */

/*
Gruppe	Anzahl	Register	Wofür sie da sind
Allzweck-Register (32 Bit)	8	EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP	Rechnen, Speicheradressen halten (EAX), Stack-Zeiger (ESP).
Segment-Register (16 Bit)	6	CS, DS, ES, FS, GS, SS	Zeigen auf deine Einträge in der GDT (0x08, 0x10).
Instruction Pointer (32 Bit)	1	EIP	Zeigt immer auf die Adresse des nächsten CPU-Befehls (kannst du nicht direkt mit mov beschreiben, nur über jmp, call, ret).
Flags-Register (32 Bit)	1	EFLAGS	Einzelne Status-Bits (z. B. ob das letzte Ergebnis 0 war, ob Interrupts an sind).
*/