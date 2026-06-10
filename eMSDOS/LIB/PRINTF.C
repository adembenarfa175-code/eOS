/* =====================================================================
 * eOS Kernel Library Subsystem - LIB/PRINTF.C
 * Safe Architecture Video Buffering & Hardware Output Terminal Interface
 * ===================================================================== */

#include "../H/KERNEL.H"

extern int vsprintf(char *str, const char *format, const char *args);

void eos_print_char(char c) {
    asm volatile (
        "mov $0x0E, %%ah\n\t"
        "mov %0, %%al\n\t"
        "mov $0x0007, %%bx\n\t"
        "int $0x10"
        :
        : "r"(c)
        : "ax", "bx"
    );
}

void eos_print_string(const char *str) {
    while (*str) {
        if (*str == '\n') {
            eos_print_char('\r');
        }
        eos_print_char(*str);
        str++;
    }
}

int eos_kprintf(const char *format, ...) {
    char print_buffer[512];
    int written;
    const char *args = (const char *)&format + sizeof(char *);
    written = vsprintf(print_buffer, format, args);
    eos_print_string(print_buffer);
    return written;
}

void eos_clear_screen(void) {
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
