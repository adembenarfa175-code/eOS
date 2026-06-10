/* =====================================================================
 * eOS Core Device Drivers - DEV/SERIAL.C
 * Developer: Professional
 * Purpose: UART COM1 Serial Interface for External System Logs
 * ===================================================================== */

#include "../H/KERNEL.H"

#define COM1_PORT 0x3F8

void dev_serial_init(void) {
    outb(COM1_PORT + 1, 0x00);    /* إيقاف المقاطعات الخاصة بالمنفذ التسلسلي */
    outb(COM1_PORT + 3, 0x80);    /* تفعيل الـ DLAB لتهيئة سرعة النقل البود */
    outb(COM1_PORT + 0, 0x03);    /* تعيين السرعة إلى 38400 باود (Divisor = 3) */
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x03);    /* 8 بت بيانات، بدون باريّتي، بت توقف واحد */
    outb(COM1_PORT + 2, 0xC7);    /* تفعيل الـ FIFO وتنظيف المخزن */
    outb(COM1_PORT + 4, 0x0B);    /* تفعيل الـ IRQs والمتحكمات */
}

int dev_serial_is_transmit_empty(void) {
    return inb(COM1_PORT + 5) & 0x20;
}

void dev_serial_putchar(char c) {
    while (dev_serial_is_transmit_empty() == 0);
    outb(COM1_PORT, c);
}

void dev_serial_write_string(const char *str) {
    while (*str) {
        dev_serial_putchar(*str++);
    }
}
