#include "windows.h"

// ربط خارجي مع مدير العمليات لنواة NT 3.1
extern int32_t PsCreateProcess(HANDLE* ProcessHandle, const char* ProcessName, uintptr_t PageDirectory);

HANDLE CreateProcessA(LPCSTR lpApplicationName, LPSTR lpCommandLine) {
    (void)lpCommandLine;
    HANDLE hProcess = 0;
    // استدعاء مباشر لمدير عمليات الـ NT
    int32_t status = PsCreateProcess(&hProcess, lpApplicationName, 0x2000000);
    return (status == 0) ? hProcess : (HANDLE)0;
}

void* VirtualAlloc(void* lpAddress, uint32_t dwSize, uint32_t flAllocationType) {
    (void)lpAddress; (void)flAllocationType;
    static uint32_t VirtualHeap = 0x600000; // تخصيص الذاكرة فوق الـ 6MB
    void* alloc = (void*)(uintptr_t)VirtualHeap;
    VirtualHeap += dwSize;
    return alloc;
}

BOOL TerminateProcess(HANDLE hProcess, uint32_t uExitCode) {
    (void)uExitCode;
    return (hProcess != 0) ? TRUE : FALSE;
}

void Sleep(DWORD dwMilliseconds) {
    // محاكاة حلقة تأخير برمجية عتادية داخل بيئة الـ Freestanding
    volatile DWORD count = dwMilliseconds * 4000;
    while(count > 0) { count--; }
}
