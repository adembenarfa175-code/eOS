/* =====================================================================
 * eOS Core Device Drivers - DEV/KEYBOARD.C
 * Developer: Professional
 * Purpose: Scancode Translation Engine for Standard US Layout
 * ===================================================================== */

#include "../H/KERNEL.H"

static const char kbd_us_map[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',   0,
  '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',   0, '*',   0,
   ' ',   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
     0,   0,   0,   0, '-',   0,   0,   0, '+',   0,   0,   0,   0,   0,
     0,   0,   0,   0,   0,   0
};

static int shift_active = 0;

char dev_keyboard_translate(unsigned char scancode) {
    /* فحص إذا كان الزر مضغوطاً أو مرفوعاً (Key Release = Scancode + 0x80) */
    if (scancode & 0x80) {
        unsigned char released = scancode & 0x7F;
        if (released == 0x2A || released == 0x36) {
            shift_active = 0;
        }
        return 0; 
    }
    
    /* التبديل لحالة الـ Shift */
    if (scancode == 0x2A || scancode == 0x36) {
        shift_active = 1;
        return 0;
    }
    
    char ascii = kbd_us_map[scancode];
    if (shift_active && ascii >= 'a' && ascii <= 'z') {
        ascii -= 32; /* تحويل الحروف لكبيرة */
    }
    return ascii;
}

unsigned char dev_keyboard_read_raw(void) {
    while (!(inb(0x64) & 1)); /* الانتظار حتى يمتلئ مخزن لوحة التحكم */
    return inb(0x60);         /* قراءة الـ Scancode المباشر من منفذ البيانات */
}
