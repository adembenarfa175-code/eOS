#include "../INC/API.H"

// الاعتماد كلياً على TYPES.H المضمنة داخل الهيدر الخاص بك ومنع استدعاء stdint الخارجية
void sys_print_char(char c) {}
void sys_print_string(const char* s) {}
char sys_read_char(void) { return 0; }
void sys_clear_screen(void) {}
void sys_execute_dir(void) {}
void sys_get_mem_info(void) {}

// تعديل نوع الإرجاع إلى int ليطابق التعريف في API.H تماماً
int sys_execute_program(const char* cmd) { 
    return 0; 
}
