#ifndef _H_CPU_H
#define _H_CPU_H
#include "TYPES.H"
static inline void cli(void) { asm volatile ("cli"); }
static inline void sti(void) { asm volatile ("sti"); }
static inline void hlt(void) { asm volatile ("hlt"); }
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
#endif
