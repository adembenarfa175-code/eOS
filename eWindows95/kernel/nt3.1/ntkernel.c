#include "ntdef.h"
#include "ntkernel.h"

// مساحة تخزين الأغراض في النواة (محاكاة لـ Non-Paged Pool الخاص بـ NT)
static uint8_t NtKernelPool[64 * 1024]; // 64 كيلوبايت لحفظ هياكل النظام
static uint32_t PoolOffset = 0;

// جداول المجدل وإدارة النظام الفرعي
PEPROCESS g_CurrentNtProcess = 0;
PETHREAD g_CurrentNtThread = 0;

PETHREAD g_ThreadQueue[32];
uint32_t g_ThreadCount = 0;
uint32_t g_NextPid = 1;

// [🔧 مدير الأغراض المصغر - Object Manager]
HANDLE ObpCreateObject(IN const char* Name, IN uint32_t Size) {
    if (PoolOffset + sizeof(OBJECT_HEADER) + Size > sizeof(NtKernelPool)) {
        return 0; // حماية من تجاوز حدود الذاكرة (Kernel Panic)
    }

    POBJECT_HEADER Header = (POBJECT_HEADER)(&NtKernelPool[PoolOffset]);
    PoolOffset += (sizeof(OBJECT_HEADER) + Size);

    Header->PointerCount = 1;
    Header->HandleCount = 1;

    int i = 0;
    while (Name[i] && i < 31) {
        Header->Name[i] = Name[i];
        i++;
    }
    Header->Name[i] = '\0';

    return (HANDLE)(Header + 1); // إرجاع المقبض مشيراً لجسد الغرض مباشرة
}

// [🏭 مدير العمليات - Process Manager]
NTSTATUS PsCreateProcess(OUT HANDLE* ProcessHandle, IN const char* ProcessName, IN uintptr_t PageDirectory) {
    PEPROCESS Process = (PEPROCESS)ObpCreateObject(ProcessName, sizeof(EPROCESS));
    if (!Process) return STATUS_UNSUCCESSFUL;

    Process->ProcessId = g_NextPid++;
    Process->DirectoryTableBase = PageDirectory;

    int i = 0;
    while (ProcessName[i] && i < 15) {
        Process->ImageFileName[i] = ProcessName[i];
        i++;
    }
    Process->ImageFileName[i] = '\0';

    *ProcessHandle = (HANDLE)Process;
    return STATUS_SUCCESS;
}

// [🧵 مدير الخيوط والمجدل - Thread & Scheduler Manager]
NTSTATUS PsCreateThread(OUT HANDLE* ThreadHandle, IN PEPROCESS Process, IN void* EntryPoint) {
    PETHREAD Thread = (PETHREAD)ObpCreateObject("NtThread", sizeof(ETHREAD));
    if (!Thread) return STATUS_UNSUCCESSFUL;

    Thread->ThreadsProcess = Process;
    Thread->State = Ready;
    Thread->Priority = 8; // الأولوية الافتراضية للنظام الكلاسيكي (Normal Priority)
    
    // إعداد الـ Stack الخاص بالخيط بشكل وهمي عتادياً
    Thread->KernelStack = (void*)(uintptr_t)(EntryPoint); 

    if (g_ThreadCount < 32) {
        g_ThreadQueue[g_ThreadCount++] = Thread;
    }

    *ThreadHandle = (HANDLE)Thread;
    return STATUS_SUCCESS;
}

// المبدل السياقي الحتمي (Context Switcher) لنواة NT
void KeContextSwitch(void) {
    static uint32_t CurrentIndex = 0;
    if (g_ThreadCount == 0) return;

    // خوارزمية Round-Robin مصغرة للتنقل بين خيوط الـ Subsystems
    CurrentIndex = (CurrentIndex + 1) % g_ThreadCount;
    g_CurrentNtThread = g_ThreadQueue[CurrentIndex];
    g_CurrentNtProcess = g_CurrentNtThread->ThreadsProcess;
    
    // هنا يتم عتادياً تحميل مسجل CR3 بـ g_CurrentNtProcess->DirectoryTableBase
}

// [🚀 نقطة انطلاق السيادة لنواة NT 3.1]
NTSTATUS NtKernelInitialize(void) {
    PoolOffset = 0;
    g_ThreadCount = 0;

    HANDLE SystemProcess;
    HANDLE InitialThread;

    // 1. خلق عملية النظام الأم (System Process)
    if (PsCreateProcess(&SystemProcess, "System", 0x100000) != STATUS_SUCCESS) {
        return STATUS_UNSUCCESSFUL;
    }

    // 2. خلق خيط الخمول الأكبر (Idle Thread) للنواة
    if (PsCreateThread(&InitialThread, (PEPROCESS)SystemProcess, (void*)0x101000) != STATUS_SUCCESS) {
        return STATUS_UNSUCCESSFUL;
    }

    g_CurrentNtThread = g_ThreadQueue[0];
    g_CurrentNtProcess = (PEPROCESS)SystemProcess;

    return STATUS_SUCCESS;
}
