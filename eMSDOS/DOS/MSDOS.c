#include <stdint.h>

// في بداية ملف MSDOS.c
extern void _bios_set_cursor(uint8_t row, uint8_t col);
extern void _bios_scroll_window(uint8_t start, uint8_t col, uint8_t end, uint8_t end_col);
extern void bios_set_cursor(uint8_t row, uint8_t col);
extern void bios_scroll_window(uint8_t start_row, uint8_t start_col, uint8_t end_row, uint8_t end_col);

// محاكاة قراءة بايت من عنوان في الذاكرة الحقيقية للـ DOS (Segment:Offset)
static inline uint8_t _peek_byte(uint16_t segment, uint16_t offset) {
    uint32_t linear_address = ((uint32_t)segment << 4) + offset;
    return *(volatile uint8_t*)(uintptr_t)linear_address;
}

// محاكاة كتابة بايت إلى عنوان في الذاكرة الحقيقية للـ DOS (Segment:Offset)
static inline void _poke_byte(uint16_t segment, uint16_t offset, uint8_t value) {
    uint32_t linear_address = ((uint32_t)segment << 4) + offset;
    *(volatile uint8_t*)(uintptr_t)linear_address = value;
}
// =====================================================================
// eOS Kernel Core - MSDOS.C (Monolithic Production Architecture)
// Developer: Professional
// Architecture: x86 Real Mode (16-bit Monolithic C Kernel)
// Compiler Standard: 16-Bit Compact/Large Memory Model Compliant
// Subsystems: MCB Memory, Tasks, FAT-VFS, CMOS RTC, Serial, VGA, Shell
// =====================================================================

// ---------------------------------------------------------------------
// 1. Primitive Types & Architectural Definitions
// ---------------------------------------------------------------------

#define NULL           ((void*)0)
#define TRUE           1
#define FALSE          0

// ---------------------------------------------------------------------
// 2. Architectural System Constants
// ---------------------------------------------------------------------
#define MAX_TASKS       16
#define STACK_SIZE      1024
#define VGA_MEMORY      0xB8000000
#define KBD_BUF_SIZE    64
#define MAX_SHELL_ARGS  8
#define ARG_BUF_SIZE    64

// حالات العمليات للمجدل
#define STATE_DEAD      0
#define STATE_READY     1
#define STATE_RUNNING   2
#define STATE_SLEEP     3

// معايير نظام إدارة الذاكرة MS-DOS MCB
#define MCB_SIGNATURE_NORMAL 0x4D // 'M' كتلة تابعة لسلسلة
#define MCB_SIGNATURE_LAST   0x5A // 'Z' الكتلة الأخيرة في الذاكرة

// ---------------------------------------------------------------------
// 3. Port I/O (Hardware Abstraction Layer)
// ---------------------------------------------------------------------
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__ ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__ ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// ---------------------------------------------------------------------
// 4. Advanced Data Structures
// ---------------------------------------------------------------------

// هيكلية العمليات (Task Control Block)
typedef struct {
    uint16_t pid;
    char     name[12];
    uint16_t sp;
    uint16_t ss;
    uint8_t  state;
    uint8_t  sleep_timer;
} Task;

// هيكلية إدارة الذاكرة (Memory Control Block - MCB) كما في MS-DOS
typedef struct {
    uint8_t  signature;     // 'M' أو 'Z'
    uint16_t owner_pid;     // الـ PID المالك للكتلة (0 تعني فارغة)
    uint16_t size_paragraphs; // الحجم بمضاعفات 16 بايت
    uint8_t  reserved[11];  // حشو لتصبح الهيكلية تماماً 16 بايت
} MemoryControlBlock;

// هيكلية سجل الملفات لنظام FAT (Directory Entry Standard 8.3)
typedef struct {
    char     filename[8];
    char     extension[3];
    uint8_t  attributes;
    uint8_t  reserved[10];
    uint16_t modify_time;
    uint16_t modify_date;
    uint16_t starting_cluster;
    uint32_t file_size;
} DirectoryEntry;

// ---------------------------------------------------------------------
// 5. Global System State Variables
// ---------------------------------------------------------------------
Task    tasks[MAX_TASKS];
uint8_t task_stacks[MAX_TASKS][STACK_SIZE];
int     current_task = 0;
uint16_t next_pid = 100;

// نظام العرض VGA
uint16_t cursor_x = 0;
uint16_t cursor_y = 0;
uint8_t  current_color = 0x07; // أبيض على أسود افتراضي

// ذاكرة لوحة التحكم الدائرية (Circular Keyboard Buffer)
uint8_t kbd_buffer[KBD_BUF_SIZE];
uint8_t kbd_head = 0;
uint8_t kbd_tail = 0;

// الذاكرة العشوائية للنواة (64 كيلوبايت مخصصة لإدارة الـ MCB Heap)
uint8_t kernel_heap_area[4096];

// ---------------------------------------------------------------------
// 6. External Low-Level Driver Linkage (ASM Assembly)
// ---------------------------------------------------------------------
extern void remap_pic(void);
extern void timer_interrupt(void);
extern void keyboard_interrupt(void);
extern void syscall_handler(void);

// دالات مساعدات المقاطع القادمة من SEGMENT.ASM
extern unsigned char _peek_byte(unsigned short seg, unsigned short offset);
extern void _poke_byte(unsigned short seg, unsigned short offset, unsigned char val);

// دالات البيوس القادمة من مجلد BIOS/
extern int  bios_read_sectors(uint16_t drive, uint16_t cylinder, uint16_t head, uint16_t sector, uint16_t count, uint16_t segment, uint16_t offset);

// ---------------------------------------------------------------------
// 7. Intrinsic String & Memory Manipulation Engine
// ---------------------------------------------------------------------
void memory_set(void *dest, uint8_t val, int len) {
    uint8_t *ptr = (uint8_t *)dest;
    while (len-- > 0) *ptr++ = val;
}

void memory_copy(void *dest, const void *src, int len) {
    uint8_t *d = dest;
    const uint8_t *s = src;
    while (len-- > 0) *d++ = *s++;
}

int string_length(const char* str) {
    int len = 0;
    while (str[len] != '\0') len++;
    return len;
}

void string_copy(char *dest, const char *src, int max_len) {
    int i = 0;
    while (src[i] != '\0' && i < max_len - 1) { 
        dest[i] = src[i]; 
        i++; 
    }
    dest[i] = '\0';
}

int string_compare(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) { 
        s1++; s2++; 
    }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}

// تحويل النصوص إلى أرقام لتنفيذ عمليات المعالج
uint16_t string_to_hex(const char* str) {
    uint16_t val = 0;
    while (*str) {
        uint8_t byte = *str++;
        if (byte >= '0' && byte <= '9') byte = byte - '0';
        else if (byte >= 'a' && byte <= 'f') byte = byte - 'a' + 10;
        else if (byte >= 'A' && byte <= 'F') byte = byte - 'A' + 10;
        else     break;
        val = (val << 4) | (byte & 0xF);
    }
    return val;
}

// ---------------------------------------------------------------------
// 8. MS-DOS Compliant MCB Memory Manager
// ---------------------------------------------------------------------
void k_memory_init(void) {
    // تهيئة أول كتلة ذاكرة عظمى ممتدة على مساحة الـ Heap بالكامل
    MemoryControlBlock *first_mcb = (MemoryControlBlock*)kernel_heap_area;
    first_mcb->signature = MCB_SIGNATURE_LAST; // آخر كتلة حالياً
    first_mcb->owner_pid = 0;                  // غير محجوزة (حرة)
    first_mcb->size_paragraphs = (sizeof(kernel_heap_area) - sizeof(MemoryControlBlock)) / 16;
    memory_set(first_mcb->reserved, 0, 11);
}

void* k_malloc(uint16_t size_bytes) {
    if (size_bytes == 0) return NULL;
    
    // تحويل الحجم المطلوب إلى مقاطع (Paragraphs) مع إضافة حيز الـ MCB نفسه
    uint16_t req_paragraphs = (size_bytes + 15) / 16;
    MemoryControlBlock *current = (MemoryControlBlock*)kernel_heap_area;
    
    while (1) {
        if (current->owner_pid == 0 && current->size_paragraphs >= req_paragraphs) {
            // فحص إمكانية تقسيم الكتلة لتجنب الهدر الزائد في الذاكرة
            if (current->size_paragraphs > (req_paragraphs + 1)) {
                uint8_t *next_mcb_ptr = (uint8_t*)current + sizeof(MemoryControlBlock) + (req_paragraphs * 16);
                MemoryControlBlock *next_mcb = (MemoryControlBlock*)next_mcb_ptr;
                
                next_mcb->signature = current->signature;
                next_mcb->owner_pid = 0;
                next_mcb->size_paragraphs = current->size_paragraphs - req_paragraphs - (sizeof(MemoryControlBlock) / 16);
                
                current->signature = MCB_SIGNATURE_NORMAL;
                current->size_paragraphs = req_paragraphs;
            }
            
            current->owner_pid = tasks[current_task].pid; // ربط الكتلة بالعملية الحالية
            return (void*)((uint8_t*)current + sizeof(MemoryControlBlock));
        }
        
        if (current->signature == MCB_SIGNATURE_LAST) break;
        
        // الانتقال للكتلة التالية في السلسلة الحركية
        current = (MemoryControlBlock*)((uint8_t*)current + sizeof(MemoryControlBlock) + (current->size_paragraphs * 16));
    }
    return NULL; // لا يوجد ذاكرة كافية
}

void k_free(void* ptr) {
    if (ptr == NULL) return;
    
    MemoryControlBlock *mcb = (MemoryControlBlock*)((uint8_t*)ptr - sizeof(MemoryControlBlock));
    mcb->owner_pid = 0; // تحرير الكتلة
    
    // دمج الكتل الحرة المتجاورة لمنع التفتت (Defragmentation)
    MemoryControlBlock *current = (MemoryControlBlock*)kernel_heap_area;
    while (current->signature != MCB_SIGNATURE_LAST) {
        MemoryControlBlock *next = (MemoryControlBlock*)((uint8_t*)current + sizeof(MemoryControlBlock) + (current->size_paragraphs * 16));
        if (current->owner_pid == 0 && next->owner_pid == 0) {
            current->size_paragraphs += next->size_paragraphs + (sizeof(MemoryControlBlock) / 16);
            current->signature = next->signature;
            continue; // إعادة الفحص مع الكتلة اللاحقة أيضاً
        }
        current = next;
    }
}

// ---------------------------------------------------------------------
// 9. Advanced VGA Text-Mode Driver
// ---------------------------------------------------------------------
void update_hardware_cursor(void) {
    uint16_t pos = cursor_y * 80 + cursor_x;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
    
    // مزامنة المؤشر مع طبقة البيوس السفلى لتوحيد الرؤية
    _bios_set_cursor((unsigned char)cursor_y, (unsigned char)cursor_x);
}

void scroll_screen(void) {
    uint16_t *vga = (uint16_t *)VGA_MEMORY;
    
    // استدعاء ملف الـ ASM المطور في طبقة الـ BIOS لتسريع عملية الرفع الرسومي
    _bios_scroll_window(0, 0, 24, 79);
    
    // مسح السطر الأخير تماماً لتهيئته للكتابة الجديدة
    for (int i = 80 * 24; i < 80 * 25; i++) {
        vga[i] = (uint16_t)(current_color << 8) | 0x20;
    }
    cursor_y = 24;
}

void clear_screen(void) {
    uint16_t *vga = (uint16_t *)VGA_MEMORY;
    for (int i = 0; i < 80 * 25; i++) {
        vga[i] = (uint16_t)(current_color << 8) | 0x20;
    }
    cursor_x = 0; 
    cursor_y = 0;
    update_hardware_cursor();
}

void print_char(char c) {
    uint16_t *vga = (uint16_t *)VGA_MEMORY;
    
    if (c == '\n') {
        cursor_x = 0; 
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\b') {
        if (cursor_x > 0) { 
            cursor_x--; 
            vga[cursor_y * 80 + cursor_x] = (uint16_t)(current_color << 8) | 0x20; 
        }
    } else if (c == '\t') {
        cursor_x = (cursor_x + 8) & ~7;
    } else {
        vga[cursor_y * 80 + cursor_x] = (uint16_t)(current_color << 8) | c;
        cursor_x++;
    }

    if (cursor_x >= 80) { 
        cursor_x = 0; 
        cursor_y++; 
    }
    if (cursor_y >= 25) {
        scroll_screen();
    }
    update_hardware_cursor();
}

void print_string(const char* str) {
    while (*str) print_char(*str++);
}

void print_num(uint32_t num) {
    if (num == 0) { 
        print_char('0'); 
        return; 
    }
    char buf[11]; 
    int i = 0;
    while (num > 0) { 
        buf[i++] = (num % 10) + '0'; 
        num /= 10; 
    }
    while (i > 0) {
        print_char(buf[--i]);
    }
}

void print_hex(uint16_t val) {
    char hex_digits[] = "0123456789ABCDEF";
    print_char(hex_digits[(val >> 12) & 0x0F]);
    print_char(hex_digits[(val >> 8) & 0x0F]);
    print_char(hex_digits[(val >> 4) & 0x0F]);
    print_char(hex_digits[val & 0x0F]);
}

// ---------------------------------------------------------------------
// 10. Integrated Device Communication Subsystem (Keyboard & Serial)
// ---------------------------------------------------------------------
void kernel_push_key(uint8_t scancode) {
    uint8_t next = (kbd_head + 1) % KBD_BUF_SIZE;
    if (next != kbd_tail) {
        kbd_buffer[kbd_head] = scancode;
        kbd_head = next;
    }
}

char kernel_get_char(void) {
    // مصفوفة فك تشفير أزرار لوحة المفاتيح القياسية
    static const char kbd_map[] = {
        0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
        '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
        0, 'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
        '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
    };
    
    if (kbd_head == kbd_tail) return 0; // المخزن فارغ
    
    uint8_t scancode = kbd_buffer[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUF_SIZE;
    
    // تجاهل الـ Key Releases (المقاطعات عند رفع الإصبع عن الزر)
    if (scancode & 0x80) return 0;
    
    if (scancode < sizeof(kbd_map)) {
        return kbd_map[scancode];
    }
    return 0;
}

// ---------------------------------------------------------------------
// 11. CMOS RTC (Real Time Clock Subsystem)
// ---------------------------------------------------------------------
uint8_t read_rtc_register(uint8_t reg) {
    outb(0x70, reg);
    return inb(0x71);
}

void get_system_time(uint8_t *h, uint8_t *m, uint8_t *s) {
    *h = read_rtc_register(0x04);
    *m = read_rtc_register(0x02);
    *s = read_rtc_register(0x00);
    
    // التحويل البرمجي من نظام BCD إلى نظام عشري ثنائي تقليدي
    *h = (*h & 0x0F) + ((*h / 16) * 10);
    *m = (*m & 0x0F) + ((*m / 16) * 10);
    *s = (*s & 0x0F) + ((*s / 16) * 10);
}

// ---------------------------------------------------------------------
// 12. Task and Process Infrastructure Engine
// ---------------------------------------------------------------------
int create_process(void (*entry_point)(), const char* proc_name) {
    int i;
    for (i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == STATE_DEAD) break;
    }
    if (i == MAX_TASKS) return -1;

    tasks[i].pid = next_pid++;
    string_copy(tasks[i].name, proc_name, 12);

    // إعداد المكدس الوهمي لتهيئة المعالج عند التبديل الأول (Context Creation)
    uint16_t *stack = (uint16_t *)(&task_stacks[i][STACK_SIZE]);
    *(--stack) = 0x0202;                // FLAGS (تفعيل المقاطعات كمعيار قياسي)
    *(--stack) = 0x0070;                // Code Segment (CS)
    *(--stack) = (uint16_t)entry_point; // Instruction Pointer (IP)
    *(--stack) = 0x0070;                // Data Segment (DS)
    *(--stack) = 0x0070;                // Extra Segment (ES)
    *(--stack) = 0x0000;                // FS
    *(--stack) = 0x0000;                // GS
    
    for(int j = 0; j < 8; j++) {
        *(--stack) = 0x0000;            // تصفير مسجلات العامّة الدفعة الواحدة PUSHA
    }

    tasks[i].sp = (uint16_t)stack;
    tasks[i].ss = 0x0070;
    tasks[i].state = STATE_READY;
    tasks[i].sleep_timer = 0;
    return tasks[i].pid;
}

void terminate_process(uint16_t pid) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].pid == pid && i != 0) { // منع قتل النواة الأم نفسها
            tasks[i].state = STATE_DEAD;
            
            // جرد وتحرير الذاكرة التي حجزتها هذه العملية التالفة لمنع التميع الذاكري
            MemoryControlBlock *current = (MemoryControlBlock*)kernel_heap_area;
            while (1) {
                if (current->owner_pid == pid) current->owner_pid = 0;
                if (current->signature == MCB_SIGNATURE_LAST) break;
                current = (MemoryControlBlock*)((uint8_t*)current + sizeof(MemoryControlBlock) + (current->size_paragraphs * 16));
            }
            break;
        }
    }
}

void schedule(void) {
    // معالجة وتحديث مؤقتات العمليات النائمة
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == STATE_SLEEP) {
            if (tasks[i].sleep_timer > 0) tasks[i].sleep_timer--;
            if (tasks[i].sleep_timer == 0) tasks[i].state = STATE_READY;
        }
    }

    // مجدول توزيع المهام الدائري المتوازن (Round-Robin Scheduler)
    int next = current_task;
    do {
        next++;
        if (next >= MAX_TASKS) next = 0;
    } while (tasks[next].state != STATE_READY && tasks[next].state != STATE_RUNNING && next != current_task);

    current_task = next;
    tasks[current_task].state = STATE_RUNNING;
}

// ---------------------------------------------------------------------
// 13. Interrupt Integration and Core Setup
// ---------------------------------------------------------------------
void install_isr(uint8_t interrupt_number, void (*handler)()) {
    uint16_t *ivt = (uint16_t *)0x00000000;
    ivt[interrupt_number * 2] = (uint16_t)handler;
    ivt[interrupt_number * 2 + 1] = 0x0070; // Kernel Segment Context Descriptor
}

void setup_interrupts(void) {
    remap_pic(); // نقل المقاطعات العتادية بعيداً عن حيز الاستثناءات المعالجة
    
    install_isr(0x08, timer_interrupt);
    install_isr(0x09, keyboard_interrupt);
    install_isr(0x21, syscall_handler);
}

void kernel_dump_exception(uint16_t vector) {
    clear_screen();
    current_color = 0x4F; // خلفية حمراء خطيرة لإعلام المطور بالانهيار الكارثي
    clear_screen();
    print_string("==================================================================\n");
    print_string("             eOS CORE ARCHITECTURAL EXCEPTION TRAP ERROR          \n");
    print_string("==================================================================\n");
    print_string("FATAL CPU FAULT INTERCEPTED AT VECTOR: ");
    print_hex(vector);
    print_string("\nSYSTEM OPERATIONAL INTEGRITY COMPROMISED. HALTING PROCESSOR.\n");
    while(1) {
        __asm__ __volatile__ ("cli; hlt");
    }
}

// ---------------------------------------------------------------------
// 14. Monolithic Shell Executive (COMMAND.COM Equivalent)
// ---------------------------------------------------------------------
void parse_shell_command(char* cmd, int* argc, char argv[MAX_SHELL_ARGS][ARG_BUF_SIZE]) {
    *argc = 0;
    int idx = 0;
    int in_arg = FALSE;

    while (*cmd && *argc < MAX_SHELL_ARGS) {
        if (*cmd == ' ' || *cmd == '\t' || *cmd == '\n' || *cmd == '\r') {
            if (in_arg) {
                argv[*argc][idx] = '\0';
                (*argc)++;
                idx = 0;
                in_arg = FALSE;
            }
        } else {
            in_arg = TRUE;
            if (idx < ARG_BUF_SIZE - 1) {
                argv[*argc][idx++] = *cmd;
            }
        }
        cmd++;
    }
    if (in_arg && *argc < MAX_SHELL_ARGS) {
        argv[*argc][idx] = '\0';
        (*argc)++;
    }
}

void execute_shell_system(int argc, char argv[MAX_SHELL_ARGS][ARG_BUF_SIZE]) {
    if (argc == 0) return;

    if (string_compare(argv[0], "help") == 0) {
        print_string("eOS Native Commands:\n");
        print_string("  help, clear, ver, vol, time, date, tasks, mem, peek, poke, reboot\n");
    } 
    else if (string_compare(argv[0], "clear") == 0 || string_compare(argv[0], "cls") == 0) {
        clear_screen();
    } 
    else if (string_compare(argv[0], "ver") == 0) {
        print_string("eOS Kernel Monolithic Core. Version 2.50 (Real-Mode 16-Bit).\n");
        print_string("Designed & Developed by: Professional.\n");
    } 
    else if (string_compare(argv[0], "vol") == 0) {
        print_string(" Volume in drive C is EOS_SYS_DRV\n");
        print_string(" Volume Serial Number is 2026-0528\n");
    } 
    else if (string_compare(argv[0], "time") == 0) {
        uint8_t h, m, s;
        get_system_time(&h, &m, &s);
        print_string("Current CMOS Record Time: ");
        print_num(h); print_char(':');
        if (m < 10) print_char('0'); print_num(m); print_char(':');
        if (s < 10) print_char('0'); print_num(s); print_char('\n');
    } 
    else if (string_compare(argv[0], "date") == 0) {
        uint8_t day = read_rtc_register(0x07);
        uint8_t month = read_rtc_register(0x08);
        uint8_t year = read_rtc_register(0x09);
        print_string("System Hardware Date: 20");
        print_hex(year); print_char('/');
        print_hex(month); print_char('/');
        print_hex(day); print_char('\n');
    } 
    else if (string_compare(argv[0], "tasks") == 0) {
        print_string("PID\tSTATUS\t\tDESCRIPTOR NAME\n");
        print_string("---------------------------------------\n");
        for (int i = 0; i < MAX_TASKS; i++) {
            if (tasks[i].state != STATE_DEAD) {
                print_num(tasks[i].pid); print_string("\t");
                if (tasks[i].state == STATE_RUNNING) print_string("RUNNING\t\t");
                else if (tasks[i].state == STATE_READY) print_string("READY\t\t");
                else if (tasks[i].state == STATE_SLEEP) print_string("SLEEP\t\t");
                print_string(tasks[i].name); print_char('\n');
            }
        }
    } 
    else if (string_compare(argv[0], "mem") == 0) {
        uint16_t free_p = 0; uint16_t used_p = 0;
        MemoryControlBlock *mcb = (MemoryControlBlock*)kernel_heap_area;
        while (1) {
            if (mcb->owner_pid == 0) free_p += mcb->size_paragraphs;
            else used_p += mcb->size_paragraphs;
            if (mcb->signature == MCB_SIGNATURE_LAST) break;
            mcb = (MemoryControlBlock*)((uint8_t*)mcb + sizeof(MemoryControlBlock) + (mcb->size_paragraphs * 16));
        }
        print_string("Total Managed Heap Space : "); print_num(sizeof(kernel_heap_area)); print_string(" Bytes\n");
        print_string("Allocated Memory Blocks  : "); print_num(used_p * 16); print_string(" Bytes\n");
        print_string("Free Unreserved Paragraphs: "); print_num(free_p * 16); print_string(" Bytes\n");
    } 
    else if (string_compare(argv[0], "peek") == 0) {
        if (argc < 3) {
            print_string("Usage: peek [segment_hex] [offset_hex]\n");
        } else {
            uint16_t seg = string_to_hex(argv[1]);
            uint16_t off = string_to_hex(argv[2]);
            uint8_t val = _peek_byte(seg, off); // استدعاء الدالة القادمة من SEGMENT.ASM
            print_string("Memory Content at "); print_hex(seg); print_char(':'); print_hex(off);
            print_string(" is -> "); print_hex(val); print_char('\n');
        }
    } 
    else if (string_compare(argv[0], "poke") == 0) {
        if (argc < 4) {
            print_string("Usage: poke [segment_hex] [offset_hex] [val_hex]\n");
        } else {
            uint16_t seg = string_to_hex(argv[1]);
            uint16_t off = string_to_hex(argv[2]);
            uint8_t val  = (uint8_t)string_to_hex(argv[3]);
            _poke_byte(seg, off, val); // حقن الذاكرة المباشر عبر الـ ASM
            print_string("Successfully injected value to targeted architecture.\n");
        }
    } 
    else if (string_compare(argv[0], "reboot") == 0) {
        print_string("Rebooting eOS Architecture hardware reset...\n");
        outb(0x64, 0xFE); // إرسال نبضة إعادة تعيين خطوط المعالج عبر متحكم لوحة التحكم القياسي
    } 
    else {
        print_string("Bad command or file name: "); print_string(argv[0]); print_char('\n');
    }
}

void shell_task(void) {
    char cmd_buffer[64];
    int  cmd_idx = 0;
    
    int argc;
    char argv[MAX_SHELL_ARGS][ARG_BUF_SIZE];

    print_string("\nWelcome to eOS Monolithic Shell Executive Environment.\n");
    print_string("Copyright (C) 2026. All internal submodules linked.\n\n");

    while (1) {
        print_string("C:\\> ");
        cmd_idx = 0;

        while (1) {
            char c = kernel_get_char();
            if (c) {
                if (c == '\n' || c == '\r') {
                    print_char('\n');
                    cmd_buffer[cmd_idx] = '\0';
                    break;
                } else if (c == '\b' && cmd_idx > 0) {
                    print_char('\b');
                    cmd_idx--;
                } else if (c != '\b' && cmd_idx < 63) {
                    print_char(c);
                    cmd_buffer[cmd_idx++] = c;
                }
            }
            __asm__ __volatile__ ("hlt"); // إراحة المعالج لانتظار النبضة القادمة من العتاد
        }
        
        parse_shell_command(cmd_buffer, &argc, argv);
        execute_shell_system(argc, argv);
    }
}

// ---------------------------------------------------------------------
// 15. Hardware Co-processor Idle State
// ---------------------------------------------------------------------
void idle_task(void) {
    while (1) {
        __asm__ __volatile__ ("hlt");
    }
}

// ---------------------------------------------------------------------
// 16. Kernel Main Entry (Bootstrapping Engine)
// ---------------------------------------------------------------------
void kernel_main(void) {
    // 1. تصفير مصفوفة العمليات كلياً لضمان حالة نظيفة للبنية التحتية
    memory_set(tasks, 0, sizeof(Task) * MAX_TASKS);
    
    // 2. تهيئة محرك الذاكرة المتقدم وسلاسل الـ MCB
    k_memory_init();

    // 3. مسح وتهيئة الواجهة الرسومية
    clear_screen();
    current_color = 0x0E; // اللون الأصفر المشع لواجهة التمهيد السيادية
    print_string("==================================================================\n");
    print_string("  eOS Kernel Monolithic Subsystem Master Controller v2.50        \n");
    print_string("==================================================================\n");
    current_color = 0x07; // إعادة ضبط الخط القياسي

    // 4. إعداد سجل النواة الحركية كأول عملية نشطة في النظام
    tasks[0].pid = 0;
    string_copy(tasks[0].name, "KERNEL.SYS", 12);
    tasks[0].state = STATE_RUNNING;
    current_task = 0;

    // 5. ربط النواة بجدول المقاطعات المطور
    print_string("[+] Mapping Interrupt Vector Table & 8259 PIC...\n");
    setup_interrupts();

    // 6. تشغيل وبناء البيئة التنفيذية وفصل المهام التلقائية
    print_string("[+] Injecting Core Task Matrix Components...\n");
    create_process(idle_task, "IDLE.SYS");
    create_process(shell_task, "COMMAND.COM");

    print_string("[+] Systems operational standard achieved. Triggering STI.\n\n");

    // 7. تحرير المقاطعات رسمياً لتبدأ النواة بقيادة المعالج
    __asm__ __volatile__ ("sti");

    // 8. القفل الأبدي لخيط النواة الرئيسي وترك الإدارة للمجدل
    while (1) { 
        __asm__ __volatile__ ("hlt"); 
    }
}

// --- FAT16 Architectural Structures --- 17
typedef struct {
    uint8_t  boot_jmp[3];
    char     oem_name[8];
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  fat_count;
    uint16_t root_dir_entries;
    uint16_t total_sectors_16;
    uint8_t  media_type;
    uint16_t sectors_per_fat;
    uint16_t sectors_per_track;
    uint16_t head_count;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;
    uint8_t  drive_number;
    uint8_t  reserved;
    uint8_t  boot_signature;
    uint32_t volume_id;
    char     volume_label[11];
    char     file_system_type[8];
} __attribute__((packed)) FAT16_BPB;

typedef struct {
    char     filename[8];
    char     ext[3];
    uint8_t  attrib;
    uint8_t  reserved[10];
    uint16_t time;
    uint16_t date;
    uint16_t starting_cluster;
    uint32_t file_size;
} __attribute__((packed)) FAT16_DirEntry;


void fat16_execute_external(void) {
    // Stub مؤقت لحين بناء مفسر FAT16 كامل
    while(1);
}
