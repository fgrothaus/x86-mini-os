.section .text

/* 
    \num = Backslash ist Schreibweise für Variablen in GAS (GNU Assembler)

*/
.macro ISR_NOERR num
.global isr\num
isr\num:
    push $0
    push $\num
    jmp isr_common_stub
.endm

.macro ISR_ERR num
.global isr\num
isr\num:
    push $\num
    jmp isr_common_stub
.endm

.macro IRQ num, vec
.global irq\num
irq\num:
    push $0
    push $\vec
    jmp irq_common_stub
.endm

/* Durch das Aufrufen der Macros werden die Blöcke in das .text Segment geschrieben. */
ISR_NOERR 0   /* Division by Zero */
ISR_ERR   13  /* General Protection Fault */
ISR_ERR   14  /* Page Fault */

/* Hardware-IRQs */
IRQ 0, 32     /* PIT Timer */
IRQ 1, 33     /* PS/2 Tastatur */


/* isr (Interrupt Service Routine — Vektoren 0–31): 
    - Für CPU-Exceptions zuständig. Also Fehler, die direkt von der CPU beim Ausführen eines Befehls ausgelöst werden (0=Division by Zero, 13=Generel Protection Fault, 14=Page Fault) */
/* irq (Interrupt Request — Vektoren 32–47):
    - Ist für Hardware Interrupts zuständig, die von außen über den PIC-Chip kommen (32=PIT Timer, 33=PS/2-Tastatur) */

.extern isr_handler /* Sagt dem Assembler, dass die Funktion von Extern (C) kommt, damit call isr_handler klappen kann */
isr_common_stub:
    pusha /* Sichert alle GPRs (General Purpose Register) auf dem Stack. %esp gehört auch dazu. */
    /* Da pusha den Wert von eax schon auf den Stack pusht, kann ds (16 Bit) in ax geschrieben werden,
    damit eax erneut auf den Stack gelegt wird, nur mit dem Wert von ds dann.
    Die Adresse im RAM erwartet 32 Bit (wie eax), deswegen der Trick.
    Die anderen Daten-Segmentregister (es, fs, gs) haben den selben Wert, wie ds, deswegen reicht ds zu sichern.
    cs und ss werden automatisch von der CPU gesichert. */
    mov %ds, %ax 
    push %eax

    /* Da der Interrupt ausgeführt werden kann, während ein Programm im Usermode läuft (Ring 3),
    muss der Kernelmodus aktiviert sein, da für das Sichern/wieder Reinladen des alten Zustands der CPU-Register
    sowie das Aufrufen von isr_handler/irq/handler (Kernelfunktionen), sonst ein Permission Fehler in der CPU getriggert wird. */
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    /* %esp wird in pusha gesichert und enthält die Adresse des Programms, welches unterbrochen wurde, z.B. 136.
    Es werden 8 Register (a 4 Byte) durch pusha gesichert, sodass esp 32 Byte Offset hat => esp=104
    Danach wird ds in ax kopiert und eax gepusht => esp=100
    esp=100 wird vor call isr_handler also auf den Stack kopiert. */
    push %esp /* durch den Push wird die 100 gespeichert, aber esp wandert auf 96. */
    call isr_handler
    add $4, %esp /* Addiert 4 Byte auf esp: 96 => 100 */
    
    /* pop verschiebt esp immer um 4 Byte nach oben (löscht quasi den aktuellsten Eintrag) und erwartet ein Regsiter, wo es den Wert hinkopieren kann. Wert muss nicht genutzt werden, aber pop erwartet das so. */
    pop %eax /* esp 100 => 104. Nach pop steckt in ax wieder der alte Zustand (evtl. Usermode) */
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    popa /* Verschiebt esp um 32 Byte: 104 => 136 */
    add $8, %esp /* räumt die Werte von isr\rum aus den Makros wieder weg */
    iret /* %cs , %eip zurückholen */

.extern irq_handler
irq_common_stub:
    pusha
    mov %ds, %ax
    push %eax

    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    push %esp /* Wegen x86 Calling Convention, liegen Funktionsparameter immer über der Funktion auf dem Stack.
    da irq_handler (siehe C) nur einen Parameter erwartet, ist der letzte push %esp der Parameter register, den die Funktion erwartet.
    Hinter dem Parameter steckt die Adresse von %ds. */
    call irq_handler
    add $4, %esp

    pop %eax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    popa
    add $8, %esp
    iret