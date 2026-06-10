#ifndef WINDOWS_H
#define WINDOWS_H

#include <stdint.h>

#define TRUE  1
#define FALSE 0
#define IN
#define OUT

typedef void* HANDLE;
typedef int32_t BOOL;
typedef uint32_t DWORD;
typedef uint16_t WORD;
typedef char* LPSTR;
typedef const char* LPCSTR;

// هياكل الأحداث والرسائل لـ USER32
typedef struct tagMSG {
    HANDLE   hwnd;
    uint32_t message;
    uint32_t wParam;
    uint32_t lParam;
    uint32_t time;
} MSG, *PMSG;

// إعلانات KERNEL32
HANDLE CreateProcessA(LPCSTR lpApplicationName, LPSTR lpCommandLine);
void* VirtualAlloc(void* lpAddress, uint32_t dwSize, uint32_t flAllocationType);
BOOL TerminateProcess(HANDLE hProcess, uint32_t uExitCode);
void Sleep(DWORD dwMilliseconds);

// إعلانات GDI32
BOOL TextOutA(HANDLE hdc, int x, int y, LPCSTR lpString, int nCount);
BOOL Rectangle(HANDLE hdc, int left, int top, int right, int bottom);
void GDI_SetPixel(int x, int y, uint8_t color);

// إعلانات USER32
HANDLE CreateWindowExA(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName, DWORD dwStyle, int X, int Y, int nWidth, int nHeight, HANDLE hWndParent, HANDLE hMenu, HANDLE hInstance, void* lpParam);
BOOL ShowWindow(HANDLE hWnd, int nCmdShow);
BOOL GetMessageA(PMSG lpMsg, HANDLE hWnd, uint32_t wMsgFilterMin, uint32_t wMsgFilterMax);

#endif
