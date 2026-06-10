/* =====================================================================
 * eOS Console Input/Output Framework - INC/CONIO.H
 * Direct Hardware Screen Buffering Hooks and Non-blocking Keyboard Intercepts
 * ===================================================================== */

#ifndef _INC_CONIO_H
#define _INC_CONIO_H

#include "API.H"

/* Direct BIOS Execution for Screen Clearance */
static inline void clrscr(void) {
    asm volatile (
        "mov $0x0600, %%ax\n\t"
        "mov $0x07, %%bh\n\t"
        "xor %%cx, %%cx\n\t"
        "mov $0x184F, %%dx\n\t"
        "int $0x10\n\t"
        "mov $0x02, %%ah\n\t"
        "xor %%bh, %%bh\n\t"
        "xor %%dx, %%dx\n\t"
        "int $0x10"
        :
        :
        : "ax", "bx", "cx", "dx"
    );
}

/* Position Cursor using BIOS Video Vector 0x10 */
static inline void gotoxy(uint8_t x, uint8_t y) {
    app_regs_t r;
    asm volatile (
        "mov $0x02, %%ah\n\t"
        "xor %%bh, %%bh\n\t"
        "mov %0, %%dh\n\t"
        "mov %1, %%dl\n\t"
        "int $0x10"
        :
        : "r"(y), "r"(x)
        : "ah", "bh", "dh", "dl"
    );
}

/* Check if keyboard has a pending keystroke (Non-blocking) */
static inline int kbhit(void) {
    uint8_t flag;
    asm volatile (
        "mov $0x01, %%ah\n\t"
        "int $0x16\n\t"
        "jnz 1f\n\t"
        "mov $0, %0\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "mov $1, %0\n\t"
        "2:"
        : "=r"(flag)
        :
        : "ah"
    );
    return (int)flag;
}

/* Fetch a raw character instantly without echoing it to terminal */
static inline char getch(void) {
    uint8_t c;
    asm volatile (
        "mov $0x00, %%ah\n\t"
        "int $0x16\n\t"
        "mov %%al, %0"
        : "=r"(c)
        :
        : "ah", "al"
    );
    return (char)c;
}

#endif /* _INC_CONIO_H */
