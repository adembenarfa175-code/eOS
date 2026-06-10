#include "emainkernel.h"

// استيراد بوابات الدخول الخاصة بالأنوية الأخرى لتأمين الربط
extern int NtKernelInitialize(void);
extern void emsdos_main(void); // دالة الدخول لنواة الـ DOS المشحونة

// كائن التحكم السيادي الافتراضي للنظام
EMAIN_KERNEL_CTRL g_SystemCoreControl;

// 📺 دالة طباعة برمجية مباشرة على شاشة الـ VGA للمراقبة في الـ 32-بت
static void emain_kprint(const char* Str, uint8_t Line) {
    uint16_t* VideoMemory = (uint16_t*)0xB8000 + (Line * 80);
    for (int i = 0; Str[i] != '\0' && i < 80; i++) {
        VideoMemory[i] = (uint16_t)Str[i] | (0x0F00); // نص أبيض على خلفية سوداء
    }
}

// [🚀 نقطة الارتكاز المركزية والنهاية الحتمية للبوتلودر]
void eMainKernelEntry(uint32_t Magic, void* BootInfo) {
    (void)Magic;
    (void)BootInfo;

    // 1. تثبيت الهوية الهندسية لـ eMainKernel
    g_SystemCoreControl.MagicSign = 0x454F535F; // "eOS_"
    g_SystemCoreControl.ActiveSubsystem = SubsystemNull;
    g_SystemCoreControl.NtKernelBase = (void*)0x100000; // النواة الحالية عند الـ 1MB

    emain_kprint("--> [eMainKernel]: Hybrid Orchestrator Initiated Successfully.", 0);

    // 2. تفعيل واستدعاء النظام الفرعي لنواة NT 3.1
    emain_kprint("--> [eMainKernel]: Launching NT 3.1 Subsystem...", 1);
    
    if (NtKernelInitialize() == 0) { // STATUS_SUCCESS
        g_SystemCoreControl.ActiveSubsystem = SubsystemNT31;
        emain_kprint("[✔] NT 3.1 Kernel Subsystem: Active & Running.", 2);
    } else {
        emain_kprint("[❌] NT 3.1 Kernel Subsystem: Boot Failure!", 2);
        return;
    }

    // 3. اختبار جسر التحول (أنت الآن جاهز لاستدعاء الـ DOS أو الـ Win95 الرسومي)
    // كمثال هندسي: سنترك النظام مستقراً في بيئة الNT الحالية.
    emain_kprint("--> [eMainKernel]: System Core is ready for Executive Multi-Subsystems.", 4);
}

// [🔄 محرك تحويل الأنماط والأنظمة الفرعية]
void eMainSwitchSubsystem(SUBSYSTEM_TYPE NewSubsystem) {
    if (g_SystemCoreControl.ActiveSubsystem == NewSubsystem) return;

    if (NewSubsystem == SubsystemMSDOS) {
        emain_kprint("[eMainKernel]: Switching to eMSDOS (Preparing V86/Real Context)...", 5);
        g_SystemCoreControl.ActiveSubsystem = SubsystemMSDOS;
        
        // هنا يتم استدعاء بوابات الـ Context Switch للعودة الآمنة أو محاكاة الـ 16-بت
        // emsdos_main();
    }
}
