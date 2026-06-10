#ifndef EMAINKERNEL_H
#define EMAINKERNEL_H

#include <stdint.h>

// تعريف أنواع الأنظمة الفرعية المدعومة في المعمارية الهجينة لـ eOS
typedef enum _SUBSYSTEM_TYPE {
    SubsystemNull,
    SubsystemMSDOS,     // بيئة الـ 16-bit Real/V86 Mode
    SubsystemWin95,     // بيئة الـ 32-bit Protected Mode الرسومية
    SubsystemNT31       // بيئة الـ NT السيادية لإدارة الأغراض والخيوط
} SUBSYSTEM_TYPE;

// هيكل كائن التحكم المركزي بالنظام (eOS Main Control Block)
typedef struct _EMAIN_KERNEL_CTRL {
    uint32_t MagicSign;
    SUBSYSTEM_TYPE ActiveSubsystem;
    void* NtKernelBase;
    void* DosKernelBase;
    uint32_t TotalMemorySize;
} EMAIN_KERNEL_CTRL, *PEMAIN_KERNEL_CTRL;

// إعلانات الدوال المشتركة
void eMainKernelEntry(uint32_t Magic, void* BootInfo);
void eMainSwitchSubsystem(SUBSYSTEM_TYPE NewSubsystem);

#endif
