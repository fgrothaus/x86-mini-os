#include "pmm.h"

static uint32_t *bitmap = 0;
static uint32_t max_frames = 0;
static uint32_t used_frames = 0;

static inline void bitmap_set(uint32_t bit) {
    // Es wird über das Bit der Index der Bitmap ermittelt und über den Modulo das gesuchte Bit.
    // Bsp. bit=35 => 35/32 = 1 (wird abgeschnitten). bit%32=35%32=3 => Index 1 Bit 3 auf 1 setzen.
    bitmap[bit / 32] |= (1 << (bit % 32));
    // Ich shifte immer Wert << Anzahl_Stellen, also ich shifte immer die 1 (0001) und n Stellen.
    // (1 << (bit % 32)) rechnet in einem separaten Register dann 0000 0000 0000 1000 aus (1 << 3)
    // Danach wird durch das Verodern nur der neue Wert verändert (die 1 aus 1000)
}

static inline void bitmap_clear(uint32_t bit) {
    bitmap[bit / 32] &= ~(1 << (bit % 32)); // Die tilde invertiert alles.
    // Es wird wieder also mit (1 << (bit % 32)) wieder 0b0000 0000 0000 1000 aufgebaut
    // und dann mit ~ 0b1111 1111 1111 0111 gemacht und dann verundet
    // 1&1 bleibt also 1, 0&1 bleibt 0 und die gesuchte 1 wird zu 0, sprich 1&0 wird 0
}

static inline int bitmap_test(uint32_t bit) {
    // Prüft, ob übergebenes Bit schon besetzt ist. Wenn ja (!=0), return 1, sonst 0 
    return (bitmap[bit / 32] & (1 << (bit % 32))) != 0;
}

// ********************************************************************************************
// pmm_init setzt die gesamte Bitmap auf 1. Der RAM ist 16 MB groß und das erste MB gehört dem BIOS, VGA, Hardware.
// pmm_mark_region_free setzt alles, was nach dem ersten MB kommt auf 0. Ab 1MB geht der Kernel los und danach kommt die Bitmap.
// In pmm_mark_region_used werden dann die zu schützenden Bereiche (Kernel, Bitmap) wieder auf 1 gesetzt.
// Alles Weitere bleibt auf 0 und steht als Frames für das Paging und somit dem Heap zur Verfügung.
// ********************************************************************************************

void pmm_init(uint32_t mem_size_kb, uint32_t bitmap_addr) {
    max_frames = (mem_size_kb * 1024) / PAGE_SIZE; // (16384 * 1024)Bytes / 4096Bytes = 4096 Maximale Pages (Frames)
    used_frames = max_frames;
    bitmap = (uint32_t*)bitmap_addr;

    uint32_t bitmap_size_dwords = (max_frames + 31) / 32; // Anzahl der uint32_t-Vars berechnen
    for (uint32_t i = 0; i < bitmap_size_dwords; i++) {
        bitmap[i] = 0xFFFFFFFF; // Initial alle Pages auf Belegt setzen.
    }
}

void pmm_mark_region_free(uint32_t base_addr, size_t size) {
    // Es werden alle Bereiche auf Verfügbar (0) gesetzt in der Bitmap, ab da, wo der Kernel losgeht (1MB).
    // Vor dem 1MB ist der Bereich für das BIOS. Durch pmm_init, wird ALLES anfangs auf 1 gesetzt, also belegt.

    // base_addr geht erst hinter dem BIOS-, VGA-, Hardware-Bereich los. Sprich das erste MB ist gesperrt und bleibt auf 1
    // und der Rest wird auf 0 gesetzt, sodass die Bitmap Einsatzbereit ist.
    uint32_t start_frame = base_addr / PAGE_SIZE; // Ermittelt Eintrag in der Bitmap. Sprich das exakte Bit in der Bitmap, welches den Zustand des Frames repräsentiert.
    uint32_t num_frames = size / PAGE_SIZE; // // num_frames abrunden. Anzahl der Frames, die frei verwendet werden können.

    for (uint32_t i = 0; i < num_frames; i++) {
        // Wenn bitmap_test = true, steht der Platz in der Bitmap auf besetzt (1).
        if (bitmap_test(start_frame + i)) {
            bitmap_clear(start_frame + i);
            used_frames--;
        }
    }
}

void pmm_mark_region_used(uint32_t base_addr, size_t size) {
    // Es werden ausgewählte Bereiche (Kernel und Bitmap) geschützt, indem Sie auf 1 gesetzt werden.
    uint32_t start_frame = base_addr / PAGE_SIZE;
    uint32_t num_frames = (size + PAGE_SIZE -1) / PAGE_SIZE; // num_frames aufrunden

    for (uint32_t i = 0; i < num_frames; i++) {
        // Wenn bitmap_test = false, steht der Platz in der Bitmap auf frei (0).
        if (!bitmap_test(start_frame + i)) {
            bitmap_set(start_frame + i);
            used_frames++;
        }
    }
}

void *pmm_alloc_frame(void) {
    if (used_frames >= max_frames) {
        return NULL;
    }

    // max_frames=4096 Frames => 4096/32=128 Einträge im Array
    for (uint32_t i = 0; i < max_frames / 32; i++) {
        // alloziere nur, wenn die Bitmap noch nicht komplett beansprucht wird.
        if (bitmap[i] != 0xFFFFFFFF) {
            for (int bit = 0; bit < 32; bit++) {
                // Es werden alle Bits durchgegangen der jeweiligen Var.
                uint32_t frame_bit_pos = i * 32 + bit; // rechnet z.B. 3 * 32 + 5 = 96 + 5 = 101te Bit aus dem Array
                if (frame_bit_pos < max_frames && !bitmap_test(frame_bit_pos)) {
                    bitmap_set(frame_bit_pos);
                    used_frames++;

                    // Es wird von der frame_bit_pos Variable einfach mal PAGE_SIZE (4096) gerechnet,
                    // damit man über die Bitmap Variable (frame_bit_pos - was ja genau ein Bit ist und einen Frame repräsentiert)
                    // dann an die Adresse des Frames kommt,
                    // der dann an den Aufrufer (Paging) returned wird. Das Paging erhält dann den Frame und mappt eine Page auf den Frame.
                    return (void*)(frame_bit_pos * PAGE_SIZE);
                }
            }
        }
    }

    return NULL;
}

void pmm_free_frame(void *frame) {
    // Diese Funktion wird erst später aufgerufen durch den Kernel, wenn ein Prozess mit exit(0) beendet wird.
    uint32_t addr = (uint32_t)frame; // Pointer auf die Adresse des physischen Frames
    uint32_t frame_idx = addr / PAGE_SIZE; // Rechnet die Framenummer wieder zurück auf die Bit-Nummer (frame_bit_pos aus pmm_alloc_frame)

    if (bitmap_test(frame_idx)) {
        bitmap_clear(frame_idx);
        used_frames--;
    }
}