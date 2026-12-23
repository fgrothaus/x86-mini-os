#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include <stddef.h>

#define PAGE_SIZE 4096

void pmm_init(uint32_t mem_size_kb, uint32_t bitmap_addr);
void pmm_mark_region_used(uint32_t base_addr, size_t size); // Ganze Region sperren
void pmm_mark_region_free(uint32_t base_addr, size_t size); // Ganze Region freigeben
void *pmm_alloc_frame(void); // Sucht das erste 0 Bit der Bitmap, setzt es auf 1 und returned Adresse
void pmm_free_frame(void *frame); // Rechnet Adresse auf 4096 zurück in einen Index und setzt Bit auf 0

#endif