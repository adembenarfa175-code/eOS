#include "../kernel32/windows.h"

// مؤشر ذاكرة الفيديو للـ VGA في النمط الرسومي (Standard Mode 13h: 320x200 256 colors)
// أو النمط النصي الكلاسيكي، سنقوم بالتحكم بالرسم الرسومي المباشر عند 0xA0000
#define VGA_GRAPHICS_MEM ((uint8_t*)0xA0000)
#define SCREEN_WIDTH 320

// رسم نقطة بلون محدد في ذاكرة كرت الشاشة
void GDI_SetPixel(int x, int y, uint8_t color) {
    if (x >= 0 && x < 320 && y >= 0 && y < 200) {
        VGA_GRAPHICS_MEM[y * SCREEN_WIDTH + x] = color;
    }
}

// دالة رسم المستطيلات البرمجية (لإنشاء خلفيات النوافذ والأزرار)
BOOL Rectangle(HANDLE hdc, int left, int top, int right, int bottom) {
    (void)hdc;
    // رسم الخطوط الأفقية للمستطيل
    for (int x = left; x <= right; x++) {
        GDI_SetPixel(x, top, 15);    // لون أبيض للحافة العلوية
        GDI_SetPixel(x, bottom, 8);  // لون رمادي غامق للحافة السفلية
    }
    // رسم الخطوط العمودية
    for (int y = top; y <= bottom; y++) {
        GDI_SetPixel(left, y, 15);
        GDI_SetPixel(right, y, 8);
    }
    // تعبئة جسد المستطيل باللون الرمادي الكلاسيكي لويندوز 95 (Color #7: Light Gray)
    for (int y = top + 1; y < bottom; y++) {
        for (int x = left + 1; x < right; x++) {
            GDI_SetPixel(x, y, 7);
        }
    }
    return TRUE;
}

// طباعة النصوص في النمط الرسومي (مصفوفة خطوط مصغرة 8x8)
BOOL TextOutA(HANDLE hdc, int x, int y, LPCSTR lpString, int nCount) {
    (void)hdc;
    // محاكاة نصية سريعة: نقوم بالكتابة على شاشة الـ VGA النصية 0xB8000 مؤقتاً لسهولة القراءة
    uint16_t* text_mem = (uint16_t*)0xB8000 + (y * 80) + x;
    for (int i = 0; i < nCount && lpString[i] != '\0'; i++) {
        text_mem[i] = (uint16_t)lpString[i] | 0x0700; // نص أسود على رمادي
    }
    return TRUE;
}
