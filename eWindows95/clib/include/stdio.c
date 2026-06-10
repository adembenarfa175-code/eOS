#include <stdio.h>
#include <string.h>
#include <stdarg.h>

// دالة داخلية لتحويل الأرقام إلى نصوص
static void itoa(int n, char* s) {
    int i, sign;
    if ((sign = n) < 0) n = -n;
    i = 0;
    do {
        s[i++] = n % 10 + '0';
    } while ((n /= 10) > 0);
    if (sign < 0) s[i++] = '-';
    s[i] = '\0';
    
    // عكس النص
    for (int j = 0, k = i - 1; j < k; j++, k--) {
        char temp = s[j];
        s[j] = s[k];
        s[k] = temp;
    }
}

// دالة الطباعة الحرفية البدائية (تكتب في ذاكرة الشاشة المحمية)
int putchar(int c) {
    static int cursor_x = 0;
    static int cursor_y = 10; // نبدأ الطباعة من السطر 10 لعدم تدمير نصوص النواة فوق
    volatile unsigned short* video_memory = (volatile unsigned short*)0xB8000;

    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else {
        int offset = cursor_y * 80 + cursor_x;
        video_memory[offset] = (unsigned short)c | 0x0F00; // نص أبيض على خلفية سوداء
        cursor_x++;
        if (cursor_x >= 80) {
            cursor_x = 0;
            cursor_y++;
        }
    }
    return c;
}

int puts(const char* s) {
    while (*s) {
        putchar(*s++);
    }
    putchar('\n');
    return 0;
}

// دالة printf القياسية المصغرة لنظامك
int printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    
    int written = 0;
    char buffer[32];

    for (const char* p = format; *p != '\0'; p++) {
        if (*p != '%') {
            putchar(*p);
            written++;
            continue;
        }
        
        p++; // تخطي '%'
        switch (*p) {
            case 'c':
                putchar(va_arg(args, int));
                written++;
                break;
            case 's': {
                const char* s = va_arg(args, const char*);
                while (*s) { putchar(*s++); written++; }
                break;
            }
            case 'd':
                itoa(va_arg(args, int), buffer);
                for (int i = 0; buffer[i] != '\0'; i++) { putchar(buffer[i]); written++; }
                break;
            default:
                putchar(*p);
                written++;
                break;
        }
    }
    va_end(args);
    return written;
}

