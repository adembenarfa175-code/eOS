#include "../win32api/kernel32/windows.h"

// نقطة دخول التطبيقات الرسومية القياسية لويندوز
void WinMain(void) {
    // 1. طلب إنشاء نافذة النظام الرئيسية من USER32
    HANDLE hDesktop = CreateWindowExA(
        0, 
        "DesktopClass", 
        "Welcome to eWindows 95", 
        0, 
        20, 20,   // الإحداثيات X , Y على الشاشة
        280, 150, // العرض والارتفاع بالبكسل
        0, 0, 0, 0
    );

    if (hDesktop != 0) {
        // 2. أمر الـ API برسم وإظهار النافذة وشريطها الأزرق الكلاسيكي
        ShowWindow(hDesktop, 1);
    }

    // 3. حلقة الرسائل السيادية (Message Loop) لابقاء النظام متفاعلاً عتادياً
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0)) {
        // إذا ضغط المستخدم زر Esc (Scancode 0x01) يمكن إنهاء الحلقة أو التحول
        if (msg.message == 0x0100 && msg.wParam == 0x01) {
            break; 
        }
    }
}
