#include "API.H"
/* =====================================================================
 * eOS Standard Input/Output User Library - INC/STDIO.H
 * High-Level Input/Output Stream Wrappers Built Over API Interrupts
 * ===================================================================== */

#ifndef _INC_STDIO_H
#define _INC_STDIO_H

#include "API.H"

#define EOF (-1)

static inline void putchar(char c) {
    app_regs_t r;
    r.ax = (SYS_WRITE_CHAR << 8) | (uint8_t)c;
    _eos_int21(&r);
}

static inline char getchar(void) {
    app_regs_t r;
    r.ax = (SYS_READ_CHAR << 8);
    _eos_int21(&r);
    return (char)(r.ax & 0xFF);
}

static inline void puts(const char *str) {
    app_regs_t r;
    uint16_t offset = (uint16_t)((uint32_t)str);
    r.ax = (SYS_PRINT_STRING << 8);
    r.dx = offset;
    _eos_int21(&r);
    putchar('\r');
    putchar('\n');
}

static inline void prints(const char *str) {
    app_regs_t r;
    uint16_t offset = (uint16_t)((uint32_t)str);
    r.ax = (SYS_PRINT_STRING << 8);
    r.dx = offset;
    _eos_int21(&r);
}

/* Base Converter for Printf Engine */
static inline void _stdio_itoa(int num, char *str, int base) {
    int i = 0;
    int is_negative = 0;
    if (num == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return;
    }
    if (num < 0 && base == 10) {
        is_negative = 1;
        num = -num;
    }
    while (num != 0) {
        int rem = num % base;
        str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        num = num / base;
    }
    if (is_negative) {
        str[i++] = '-';
    }
    str[i] = '\0';
    
    /* Reverse String */
    int start = 0;
    int end = i - 1;
    while (start < end) {
        char temp = str[start];
        str[start] = str[end];
        str[end] = temp;
        start++;
        end--;
    }
}

/* User-space Minimal Format Printf Implementation */
static inline void printf(const char *fmt, ...) {
    char **arg = (char **)&fmt;
    arg++;
    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            char buf[32];
            if (*fmt == 'd') {
                int val = *((int *)arg);
                _stdio_itoa(val, buf, 10);
                prints(buf);
                arg++;
            } else if (*fmt == 'x') {
                int val = *((int *)arg);
                _stdio_itoa(val, buf, 16);
                prints(buf);
                arg++;
            } else if (*fmt == 's') {
                char *s = *arg;
                prints(s);
                arg++;
            } else if (*fmt == 'c') {
                char c = *((char *)arg);
                putchar(c);
                arg++;
            }
        } else {
            if (*fmt == '\n') {
                putchar('\r');
            }
            putchar(*fmt);
        }
        fmt++;
    }
}

#endif /* _INC_STDIO_H */
