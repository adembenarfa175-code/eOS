#include "../kernel32/windows.h"

// هيكل النوافذ الداخلي لـ User32
typedef struct _WND_INTERNAL {
    int x, y, width, height;
    char Title[64];
    HANDLE Handle;
} WND_INTERNAL;

static WND_INTERNAL g_WindowPool[16];
static uint32_t g_WindowCount = 0;

// [🪟 دالة خلق النوافذ السيادية الكلاسيكية - CreateWindowExA]
HANDLE CreateWindowExA(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName, DWORD dwStyle, int X, int Y, int nWidth, int nHeight, HANDLE hWndParent, HANDLE hMenu, HANDLE hInstance, void* lpParam) {
    (void)dwExStyle; (void)lpClassName; (void)dwStyle; (void)hWndParent; (void)hMenu; (void)hInstance; (void)lpParam;

    if (g_WindowCount >= 16) return (HANDLE)0;

    WND_INTERNAL* wnd = &g_WindowPool[g_WindowCount];
    wnd->x = X;
    wnd->y = Y;
    wnd->width = nWidth;
    wnd->height = nHeight;
    wnd->Handle = (HANDLE)(g_WindowCount + 1);

    int i = 0;
    while (lpWindowName[i] && i < 63) {
        wnd->Title[i] = lpWindowName[i];
        i++;
    }
    wnd->Title[i] = '\0';

    g_WindowCount++;
    return wnd->Handle;
}

// [📺 إظهار ورسم النافذة على الشاشة عبر استدعاء GDI32]
BOOL ShowWindow(HANDLE hWnd, int nCmdShow) {
    (void)nCmdShow;
    uintptr_t id = (uintptr_t)hWnd - 1;
    if (id >= g_WindowCount) return FALSE;

    WND_INTERNAL* wnd = &g_WindowPool[id];

    // 1. استدعاء GDI لرسم هيكل ومستطيل النافذة الكلاسيكي
    Rectangle((HANDLE)1, wnd->x, wnd->y, wnd->x + wnd->width, wnd->y + wnd->height);
    
    // 2. رسم شريط العنوان الأزرق الكلاسيكي لويندوز (Blue Title Bar)
    for (int y = wnd->y + 2; y < wnd->y + 15; y++) {
        for (int x = wnd->x + 2; x < wnd->x + wnd->width - 2; x++) {
            GDI_SetPixel(x, y, 1); // اللون رقم 1 في الـ VGA هو الأزرق الداكن (Windows Title Color)
        }
    }

    // 3. طباعة اسم النافذة فوق شريط العنوان
    int title_len = 0;
    while(wnd->Title[title_len]) title_len++;
    TextOutA((HANDLE)1, wnd->x + 5, wnd->y + 3, wnd->Title, title_len);

    return TRUE;
}

// [📡 محرك جلب الرسائل وضغطات الأزرار للنوافذ - GetMessageA]
BOOL GetMessageA(PMSG lpMsg, HANDLE hWnd, uint32_t wMsgFilterMin, uint32_t wMsgFilterMax) {
    (void)hWnd; (void)wMsgFilterMin; (void)wMsgFilterMax;
    
    // فحص عتاد لوحة المفاتيح عبر المنفذ 0x60
    if ((*(volatile uint8_t*)0x64 & 1) == 1) {
        uint8_t scancode = *(volatile uint8_t*)0x60;
        
        lpMsg->message = 0x0100; // WM_KEYDOWN القياسي لويندوز
        lpMsg->wParam = scancode;
        return TRUE;
    }
    
    Sleep(10); // تهدئة المعالج لمنع الاستهلاك العالي
    return TRUE;
}
