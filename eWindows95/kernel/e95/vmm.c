#include "e95.h"

void vmm_init(void) {
    g_sys_block.v86_monitor_active = 1;
    g_sys_block.current_state = SYS_STATE_VMM_ACTIVE;
    // هنا يتم ربط المقاطعة رقم 13 (Exception 13 - GPF) بجدول الـ IDT الخاص بـ 32-بت لتعمل كمراقب للنظام
}

// آلية حقن المعالج بمسجلات الـ V86 والعودة المزيفة بالـ IRET للوصول لنمط الـ Sandbox 16-بت
void vmm_switch_to_v86(uint32_t ss, uint32_t esp, uint32_t cs, uint32_t eip) {
    __asm__ __volatile__(
        "pushl %0\n\t"    // دفع مسجل المقطع SS الخاص بـ V86
        "pushl %1\n\t"    // دفع مؤشر المكدس ESP الخاص بـ V86
        "pushl %2\n\t"    // دفع الـ EFLAGS المتطورة مع دمج علم الـ VM Flag
        "pushl %3\n\t"    // دفع مسجل مقطع الكود CS الخاص بـ V86
        "pushl %4\n\t"    // دفع مؤشر التعليمات IP
        "iret\n\t"        // الأمر السحري: المعالج يقرأ المعطيات ويتحول فوراً لنمط الـ V86 العتادي
        :
        : "r"(ss), "r"(esp), "r"(EFLAGS_IF | EFLAGS_VM), "r"(cs), "r"(eip)
    );
}

// دالة تفكيك اعتراض الحماية العام (General Protection Fault Monitor)
// يتم استدعاؤها من الـ ISR.ASM عندما يحاول تطبيق الـ DOS استدعاء مقاطعة عتادية أو برمجية
void handle_v86_gpf(V86Context *ctx) {
    // فحص هل الخطأ ناتج عن محاولة استدعاء أمر المقاطعة البرمجية (Opcode: 0xCD)
    uint8_t *opcode = (uint8_t *)((ctx->cs << 4) + ctx->eip);
    
    if (*opcode == 0xCD) { // أمر "INT" في لغة الآلة للـ x86
        uint8_t interrupt_vector = *(opcode + 1);
        
        if (interrupt_vector == 0x21) {
            // محاكاة واحتواء مقاطعة الـ MS-DOS السيادية!
            // هنا نلتقط ما يريده تطبيق الـ DOS في مسجل AH ونترجمه برمجياً
            uint8_t dos_function = (ctx->eax >> 8) & 0xFF;
            
            if (dos_function == 0x4C) {
                // دالة إنهاء التطبيق في DOS (Terminate Process)
                // نوقف بيئة الـ V86 ونعود بأمان لسيطرة النواة 32-بت
                g_sys_block.v86_monitor_active = 0;
                g_sys_block.current_state = SYS_STATE_RUNNING;
                ctx->eip += 2; // تجاوز الأمر لكي لا يقع المعالج في حلقة تكرار الخطأ
                return;
            }
        }
        
        // دفع مؤشر التعليمات ليتجاوز البايتين الخاصين بأمر INT [Vector]
        ctx->eip += 2;
    } else {
        // إذا كان الخطأ ليس أمر مقاطعة، بل محاولة اختراق حقيقية للعتاد من برنامج تالف، يتم تجميد النظام لحماية المعالج
        g_sys_block.current_state = SYS_STATE_PANIC;
        volatile char *vga = (volatile char*)0xB8000;
        vga[0] = 'G'; vga[1] = 0x4F; // شاشة حمراء خطيرة لإعلام المطور
        vga[2] = 'P'; vga[3] = 0x4F;
        vga[4] = 'F'; vga[5] = 0x4F;
        while(1) { __asm__ __volatile__("cli; hlt"); }
    }
}
