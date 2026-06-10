#include "API.H"
/* =====================================================================
 * eOS Standard Utility Library - INC/STDLIB.H
 * Memory Management Allocation Vectors, Process Control & Utilities
 * ===================================================================== */

#ifndef _INC_STDLIB_H
#define _INC_STDLIB_H

#include "API.H"

static inline void exit(int status) {
    app_regs_t r;
    r.ax = (SYS_EXIT << 8) | (uint8_t)(status & 0xFF);
    _eos_int21(&r);
    while(1); /* Safety Lock */
}

/* Request paragraphs of memory (1 paragraph = 16 bytes) from MS-DOS heap */
static inline void* malloc_para(uint16_t paragraphs) {
    app_regs_t r;
    r.ax = (SYS_ALLOC_MEM << 8);
    r.bx = paragraphs;
    _eos_int21(&r);
    
    /* If Carry Flag is set, allocation failed */
    if (r.flags & 0x0001) {
        return NULL;
    }
    /* AX contains the segment address of allocated block */
    return (void*)((uintptr_t)r.ax);
}

static inline int free_segment(uint16_t segment) {
    app_regs_t r;
    r.ax = (SYS_FREE_MEM << 8);
    r.es = segment;
    _eos_int21(&r);
    return (r.flags & 0x0001) ? 0 : 1;
}

static inline int abs(int j) {
    return (j < 0) ? -j : j;
}

static inline long labs(long j) {
    return (j < 0) ? -j : j;
}

/* Pseudo-Random Number Generation Subsystem */
static unsigned long _next_rand_seed = 1;

static inline int rand(void) {
    _next_rand_seed = _next_rand_seed * 1103515245 + 12345;
    return (unsigned int)(_next_rand_seed / 65536) % 32768;
}

static inline void srand(unsigned int seed) {
    _next_rand_seed = seed;
}

#endif /* _INC_STDLIB_H */
