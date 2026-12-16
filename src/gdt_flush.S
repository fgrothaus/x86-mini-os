.section .text
.global gdt_flush
.type gdt_flush, @function
gdt_flush:
    
    mov 4(%esp), %eax /* mov geht vom esp aus offset 4 Bytes weiter, dereferenziert den Wert hinter der Adresse und kopiert ihn nach %eax */

    /*  lgdt ist ein fest verdrahteter CPU-Befehl, der die sechs Bytes (48 Bit)
        meines gdt_ptr Structs in das 48 Bit CPU-Register (GDTR) direkt auf dem Prozessor Chip kopiert */
    /* lgdt (%eax) Wieder (), weil nur %eax die Adresse von eax selbst übergeben würde. mit () dereferenziert die Adresse von mov reinkopiert wurde
    */

    lgdt (%eax) /* lgdt liest die Adresse, die hinter eax steht aus (&gdt_pointer 6 Bytes) und weiß dadurch,
                wie groß die gdt ist und an welcher Adresse das Array liegt. So kommt die CPU von dem gdt Register
                immer direkt an die korrekte Adresse im RAM */

    /* Daten-Segmentregister auf Offset 0x10 (Eintrag 2 = Kernel Data) setzen */
    /* ax ist das Teilregister von eax. eax = 32 Bit, ax = 16 Bit.
    Segmentregister sind immer 16 Bit groß (%ds, %es, %fs, %gs, %ss) 
    %cs = Code Segment ()
    %ds = Data Segment (Standardsegment für alle normalen Datenzugriffe - Variablen, Arrays, Structs)
    %ss = Stack Segment (Segment für den Stack - push, pop, call, ret, %esp)
    %es = Extra Segmen (Zusatz Datensegment)
    %fs & %gs = Weitere Zusatzsegmente 
    */

    /* Die GDT hat 8 Byte große Einträge. [0]=Offset0 (Null-Descriptor) [1]=Offset8 (Kernel Code) [2]=Offset16 (Kernel Data). */
    mov $0x10, %ax /* Schreibt die Zahl 16 in das Teilregister ax, sprich von Kernel Data aus. */
    
    /* In den Segmentregistern werden beim Booten die Rechteinformationen der GDT gespeichert.
    Die Segmentregister bleiben also dauerhaft gespeichert, es sei denn, es wird in den User Mode gewechselt.
    Die CPU prüft für jede Operation blitzschnell, ob die GDT das erlaubt, oder nicht.
    
    Die CPU kann untschiedlich viele Bytes auf einmal lesen, also z.B. 4 oder 8. Sprich in der Schaltung der CPU ist fest verdrahtet,
    an welcher Stelle limit_low, access, etc. ist und dementsprechend schaltet sie in dem Fall dann 8 Byte auf einmal. 
    
    Jedes Segmentregister bekommt eine eigene Kopie des Kernel Data Eintrags und 
    sichert sie in seinem eigenen Segmentregister-Cache (Shadow Register 64 Bit) */
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    /* Code-Segment (%cs) lässt sich NUR per Far-Jump auf Offset 0x08 (Kernel Code) neu laden
    ljmp = long jumo hat im Befehl %cs fest verdrahtet. Es passieren zwei Sachen. 1. lade das Byte von Kernel Code 0x08 in %cs
    und setze den Instruction Pointer %eip auf .flush_done  */
    ljmp $0x08, $.flush_done

.flush_done:
    ret /* durch ret wird die Rücksprungadresse am Ende vom Stack runtergezogen und der esp wandert wieder um 4 Byte nach oben auf die vorherige Adresse, sprich zurück zu gdt.c -> gdt_init */

/*
Gruppe	Anzahl	Register	Wofür sie da sind
Allzweck-Register (32 Bit)	8	EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP	Rechnen, Speicheradressen halten (EAX), Stack-Zeiger (ESP).
Segment-Register (16 Bit)	6	CS, DS, ES, FS, GS, SS	Zeigen auf deine Einträge in der GDT (0x08, 0x10).
Instruction Pointer (32 Bit)	1	EIP	Zeigt immer auf die Adresse des nächsten CPU-Befehls (kannst du nicht direkt mit mov beschreiben, nur über jmp, call, ret).
Flags-Register (32 Bit)	1	EFLAGS	Einzelne Status-Bits (z. B. ob das letzte Ergebnis 0 war, ob Interrupts an sind).
*/