#include "e95.h"

SystemEnvironmentBlock g_sys_block;

// دالة الطباعة المحمية المباشرة لشاشة الـ VGA (32-Bit Console Component)
void k95_print(const char* str, uint8_t color) {
    volatile char *vga = (volatile char*)0xB8000; // مسار الـ VGA في الـ Physical Memory
    static int cursor_offset = 0;
    
    while (*str) {
        if (*str == '\n') {
            cursor_offset = (cursor_offset / 160 + 1) * 160;
        } else {
            vga[cursor_offset++] = *str;
            vga[cursor_offset++] = color;
        }
        str++;
    }
}

// تهيئة البيانات السنوية للنظام كـ Single Source of Truth
void e95_kernel_init_metadata(uint32_t mem_size, uint32_t kernel_base) {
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

    g_sys_block.total_memory_kb = mem_size;
    g_sys_block.kernel_base_address = kernel_base;
    g_sys_block.current_state = SYS_STATE_BOOTSTRAPPING;
    g_sys_block.v86_monitor_active = 0;
}

// المدخل الرئيسي لنواة شيكاغو 32-بت القادم من الـ Bootloader
void e95_kernel_main(uint32_t magic, uint32_t mbd_structure) {
    // 1. تهيئة مصفوفة البيانات الأساسية
    e95_kernel_init_metadata(65536, 0x100000); // افتراض 64MB RAM، وبداية النواة عند الـ 1MB الأول

    // 2. تفعيل نظام الصفحات والذاكرة الافتراضية المستقرة
    init_paging();
    
    k95_print("[e95] Virtual Memory Manager initialized via identity mapping.\n", 0x0A); // خط أخضر

    // 3. تهيئة مدير الآلات الافتراضية لمحاكاة الـ DOS القديم
    vmm_init();
    k95_print("[e95] Virtual 8086 Hardware Monitor Armed (VxD Core Native Layout).\n", 0x0B); // خط سماوي

    // 4. قفزة التحديث - الانتقال لتشغيل بيئة الـ GUI أو تسليم الإدارة للـ Scheduler
    g_sys_block.current_state = SYS_STATE_GUI_LOADING;
    k95_print("[e95] Initializing Win32 GUI Subsystem Layers (GDI32/USER32)...\n", 0x0F);

    // حلقة حجز المعالج الأساسية لانتظار المقاطعات العتادية
    while (1) {
        __asm__ __volatile__ ("hlt");
    }
}

// معالج استثناء الحماية العامة (Exception 13: General Protection Fault) المطلوب من قبل isr32.asm
void exception_13_flat_handler(void) {
    // طباعة رسالة خطأ على شاشة الـ VGA أو إدخال المعالج في حالة حلقة مستمرة (Halt)
    volatile uint16_t* video_memory = (volatile uint16_t*)0xB8000;
    const char* error_msg = "KERNEL PANIC: GENERAL PROTECTION FAULT (EXCEPTION 13)";
    for (int i = 0; error_msg[i] != '\0'; i++) {
        video_memory[i] = (uint16_t)error_msg[i] | 0x4F00; // نص أبيض على خلفية حمراء
    }
    while(1) { __asm__ __volatile__("cli; hlt"); }
}
