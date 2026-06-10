// =====================================================================
// eOS Command Line Interpreter - CMD/COMMAND.C
// Developer: Professional
// Architecture: User-Mode Shell Application (Supports External Programs)
// =====================================================================

#include "../INC/API.H"
#include "../INC/STRING.H"

#define MAX_CMD_LEN 128

// دالة قراءة سطر كامل من المستخدم عبر الـ API
void get_user_input(char* buffer, int max_len) {
    int i = 0;
    char c;
    while (1) {
        c = sys_read_char(); // استدعاء النواة لانتظار ضغطة زر
        
        if (c == '\n' || c == '\r') {
            sys_print_char('\n');
            buffer[i] = '\0';
            break;
        } else if (c == '\b') {
            if (i > 0) {
                sys_print_char('\b');
                sys_print_char(' '); // مسح الحرف من الشاشة
                sys_print_char('\b');
                i--;
            }
        } else if (c >= 32 && c <= 126 && i < max_len - 1) { // حروف قابلة للطباعة
            sys_print_char(c);
            buffer[i++] = c;
        }
    }
}

// الدالة الرئيسية للـ Shell
void command_main() {
    char cmd_buffer[MAX_CMD_LEN];

    sys_clear_screen();
    sys_print_string("====================================================\n");
    sys_print_string(" eOS Command Line Executive (COMMAND.COM) Loaded.\n");
    sys_print_string(" Subsystem: External Process Loader Active.\n");
    sys_print_string(" Type 'HELP' for a list of internal commands.\n");
    sys_print_string("====================================================\n\n");

    while (1) {
        // طباعة الموجه المخصص الذي طلبته
        sys_print_string("(C://USER0/)-(DOS@eOS)-$ ");
        
        // التقاط الأمر
        get_user_input(cmd_buffer, MAX_CMD_LEN);

        // تجاهل الإدخال الفارغ
        if (cmd_buffer[0] == '\0') {
            continue;
        }

        // 1. تحليل الأوامر الداخلية (Internal Commands)
        if (strcmp(cmd_buffer, "DIR") == 0 || strcmp(cmd_buffer, "dir") == 0) {
            sys_execute_dir(); 
        } 
        else if (strcmp(cmd_buffer, "CLS") == 0 || strcmp(cmd_buffer, "cls") == 0) {
            sys_clear_screen();
        } 
        else if (strcmp(cmd_buffer, "MEM") == 0 || strcmp(cmd_buffer, "mem") == 0) {
            sys_get_mem_info();
        } 
        else if (strcmp(cmd_buffer, "VER") == 0 || strcmp(cmd_buffer, "ver") == 0) {
            sys_print_string("\neOS Architecture Version 2.5\n");
            sys_print_string("Core Developed by: Professional\n\n");
        }
        else if (strcmp(cmd_buffer, "HELP") == 0 || strcmp(cmd_buffer, "help") == 0) {
            sys_print_string("\neOS Internal Commands:\n");
            sys_print_string("  DIR  - Displays a list of files and subdirectories.\n");
            sys_print_string("  CLS  - Clears the screen.\n");
            sys_print_string("  MEM  - Displays system memory status.\n");
            sys_print_string("  VER  - Displays the OS version.\n");
            sys_print_string("  HELP - Provides Help information.\n\n");
        }
        // 2. معالجة الأوامر الخارجية (External Commands / Executables)
        else {
            // محاولة استدعاء البرنامج الخارجي من المجلد /DOS/CMD/ عبر النواة
            // الدالة ترجع 0 في حال النجاح، أو -1 إذا لم تجد الملف
            int status = sys_execute_program(cmd_buffer);
            
            if (status == -1) {
                sys_print_string("Bad command or file name: '");
                sys_print_string(cmd_buffer);
                sys_print_string("'\n");
            }
        }
    }
}

