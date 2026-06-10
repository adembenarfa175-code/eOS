#ifndef E95_SYSTEM_H
#define E95_SYSTEM_H

// الأنواع البرمجية الأساسية لمعمارية 32-بت المحمية
typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;
typedef unsigned long long uint64_t;

#define NULL           ((void*)0)
#define TRUE           1
#define FALSE          0

// بيانات هوية النظام التاريخية (Legacy Metadata)
#define E95_OS_NAME          "eWindows 95"
#define E95_OS_VERSION       "4.00.950"
#define E95_OS_CODENAME      "Chicago"
#define E95_OS_RELEASE_YEAR  "2026"
#define E95_DEVELOPER        "Professional"

// أعلام مسجل المعالج الممتد EFLAGS
#define EFLAGS_IF            0x00000200 // تفعيل المقاطعات العتادية
#define EFLAGS_VM            0x00020000 // تفعيل نمط الـ Virtual 8086 Mode

// الحالات التشغيلية لنواة شيكاغو
typedef enum {
    SYS_STATE_BOOTSTRAPPING = 0,
    SYS_STATE_VMM_ACTIVE,
    SYS_STATE_GUI_LOADING,
    SYS_STATE_RUNNING,
    SYS_STATE_PANIC
} SystemState;

// السجل المركزي لمعلومات النظام (System Environment Block)
typedef struct {
    char         os_name[32];
    char         version[16];
    char         codename[16];
    uint32_t     total_memory_kb;
    uint32_t     kernel_base_address;
    SystemState  current_state;
    uint8_t      v86_monitor_active;
} __attribute__((packed)) SystemEnvironmentBlock;

// هيكلية المكدس أثناء حدوث مقاطعة في نمط V86 (تأتي من العتاد مباشرة)
typedef struct {
    // مسجلات الدفعة الواحدة PUSHAD
    uint32_t edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax;
    // مسجلات المقاطع والمقاطعات الأساسية
    uint32_t gs, fs, es, ds;
    uint32_t error_code;
    uint32_t eip, cs, eflags;
    // مسجلات المكدس والمقاطع الخاصة بنمط V86 المحاكى
    uint32_t v86_esp, v86_ss;
    uint32_t v86_es, v86_ds, v86_fs, v86_gs;
} __attribute__((packed)) V86Context;

// الإعلانات عن الدوال المتاحة عبر النواة
extern SystemEnvironmentBlock g_sys_block;
void e95_kernel_init_metadata(uint32_t mem_size, uint32_t kernel_base);
void init_paging(void);
void vmm_init(void);
void vmm_switch_to_v86(uint32_t ss, uint32_t esp, uint32_t cs, uint32_t eip);
void handle_v86_gpf(V86Context *ctx);

// دالات التحكم العتادي السريعة
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__ ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__ ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

#endif // E95_SYSTEM_H
