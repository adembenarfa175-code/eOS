#ifndef NTDEF_H
#define NTDEF_H

#include <stdint.h>

// تعريف الماكروز والأنواع الأساسية لويندوز NT
#define IN
#define OUT
typedef int32_t LONG;
typedef LONG NTSTATUS;

#define STATUS_SUCCESS          ((NTSTATUS)0x00000000L)
#define STATUS_UNSUCCESSFUL     ((NTSTATUS)0xC0000001L)

typedef void* HANDLE;

// حالة الخيط داخل النواة
typedef enum _THREAD_STATE {
    Initialized,
    Ready,
    Running,
    Terminated
} THREAD_STATE;

// ترويسة الغرض القياسية (Object Header) - النواة تعامل كل شيء كـ Object
typedef struct _OBJECT_HEADER {
    uint32_t PointerCount;
    uint32_t HandleCount;
    char Name[32];
} OBJECT_HEADER, *POBJECT_HEADER;

// هيكل العملية السيادي (Executive Process Block - EPROCESS)
typedef struct _EPROCESS {
    OBJECT_HEADER ObjectHeader;
    uint32_t ProcessId;
    uintptr_t DirectoryTableBase; // CR3 الخاص بالعملية لتوفير الحماية الافتراضية
    char ImageFileName[16];
} EPROCESS, *PEPROCESS;

// هيكل الخيط التنفيذي (Executive Thread Block - ETHREAD)
typedef struct _ETHREAD {
    OBJECT_HEADER ObjectHeader;
    void* KernelStack;
    void* UserStack;
    struct _EPROCESS* ThreadsProcess;
    THREAD_STATE State;
    uint32_t Priority;
} ETHREAD, *PETHREAD;

#endif
