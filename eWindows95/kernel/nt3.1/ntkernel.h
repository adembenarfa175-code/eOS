#ifndef NTKERNEL_H
#define NTKERNEL_H

#include "ntdef.h"

// إعلانات الدوال الأساسية لنواة NT 3.1
HANDLE ObpCreateObject(IN const char* Name, IN uint32_t Size);
NTSTATUS PsCreateProcess(OUT HANDLE* ProcessHandle, IN const char* ProcessName, IN uintptr_t PageDirectory);
NTSTATUS PsCreateThread(OUT HANDLE* ThreadHandle, IN PEPROCESS Process, IN void* EntryPoint);
void KiInitializeScheduler(void);
void KeContextSwitch(void);
NTSTATUS NtKernelInitialize(void);

#endif
