#include "e95.h"

// حجز مساحة السجل المركزي في الذاكرة السيادية للنواة
SystemEnvironmentBlock g_sys_block;

// دالة تهيئة مخزن معلومات النظام
void e95_kernel_init_metadata(uint32_t mem_size, uint32_t kernel_base) {
    // نسخ النصوص التعريفية بأمان إلى السجل
    // (بما أننا في بيئة النواة، نستخدم الدوال المباشرة أو دوال String الخاصة بك)
    int i;
    
    char name[] = E95_OS_NAME;
    for(i = 0; name[i] != '\0' && i < 31; i++) g_sys_block.os_name[i] = name[i];
    g_sys_block.os_name[i] = '\0';

    char ver[] = E95_OS_VERSION;
    for(i = 0; ver[i] != '\0' && i < 15; i++) g_sys_block.version[i] = ver[i];
    g_sys_block.version[i] = '\0';

    char code[] = E95_OS_CODENAME;
    for(i = 0; code[i] != '\0' && i < 15; i++) g_sys_block.codename[i] = code[i];
    g_sys_block.codename[i] = '\0';

    // ضبط المتغيرات المعمارية
    g_sys_block.total_memory_kb = mem_size;
    g_sys_block.kernel_base_address = kernel_base;
    g_sys_block.current_state = SYS_STATE_BOOTSTRAPPING;
    g_sys_block.v86_monitor_active = 0; // سيفعل لاحقاً عند تشغيل الـ VMM
}

// دالة استعراض بيانات السيادة عند التمهيد
void e95_display_system_credentials(void) {
    // هنا سنقوم لاحقاً بربطها بدالة الطباعة الخاصة بـ 32-بت 
    // لكي تعلن النواة عن نفسها في الشاشة فور الانتقال للـ Protected Mode
}

