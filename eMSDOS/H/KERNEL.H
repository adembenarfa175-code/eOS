#ifndef _H_KERNEL_H
#define _H_KERNEL_H
#include "TYPES.H"
#include "CPU.H"
#include "DOS.H"

/* --- Memory Map --- */
#define KERNEL_BASE 0x0070
#define VID_MEM     0xB800
#define IVT_BASE    0x0000

/* --- System Constants --- */
#define TICK_RATE   18
#define MAX_TASKS   16

/* --- Kernel Structs --- */
typedef struct {
    uint16_t ax, bx, cx, dx, si, di, bp, sp;
    uint16_t ds, es, ss, cs, ip, flags;
} context_t;

typedef struct {
    uint16_t pid;
    uint16_t sp;
    uint16_t ss;
    uint8_t state;
    char name[16];
} pcb_t;

/* --- Internal Functions --- */
void kernel_panic(const char* msg);
void schedule(void);
void init_gdt(void);
void init_idt(void);

/* --- Extended Macros for Professional Devs --- */
#define ENABLE_IRQ(x) outb(0x21, inb(0x21) & ~(1 << x))
#define DISABLE_IRQ(x) outb(0x21, inb(0x21) | (1 << x))

#endif
