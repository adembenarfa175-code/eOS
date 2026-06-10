; ==============================================================================
; eOS INTERRUPT SERVICE ROUTINES (DOS/ISR.ASM)
; Developer: Professional
; Architecture: x86 Real Mode (16-bit)
; Purpose: High-Precision Context Switcher, PIC Remapping, & INT 0x21 Multi-Bridge
; Status: Fully Expanded & Synchronized with INC/API.H and DOS/MSDOS.C
; ==============================================================================
[bits 16]

; ------------------------------------------------------------------------------
; SECTION 1: GLOBAL EXPORTS & EXTERNAL IMPORTS
; ------------------------------------------------------------------------------
global timer_interrupt
global _timer_interrupt
global keyboard_interrupt
global _keyboard_interrupt
global syscall_handler
global _syscall_handler
global remap_pic

; ربط دالات النواة من ملف MSDOS.C
extern schedule
extern _schedule
extern current_task
extern _current_task
extern tasks
extern _tasks
extern kernel_push_key
extern _kernel_push_key
extern kernel_get_char
extern _kernel_get_char
extern print_char
extern _print_char
extern print_string
extern _print_string
extern k_malloc
extern _k_malloc
extern terminate_process
extern _terminate_process
extern fat16_execute_external       ; ربط وظيفة الـ FAT16 الجديدة
extern _fat16_execute_external      ; لدعم التجميع القياسي بالـ Underscore

; ------------------------------------------------------------------------------
; SECTION 2: ARCHITECTURAL CONSTANTS
; ------------------------------------------------------------------------------
TASK_SIZE       equ 20
OFFSET_SP       equ 14
OFFSET_SS       equ 16
KERNEL_DS       equ 0x0070
PIC1_COMMAND    equ 0x20
PIC1_DATA       equ 0x21
PIC2_COMMAND    equ 0xA0
PIC2_DATA       equ 0xA1
PIC_EOI         equ 0x20

; ------------------------------------------------------------------------------
; SECTION 3: ARCHITECTURAL MACROS FOR CONTEXT PRESERVATION
; ------------------------------------------------------------------------------
%macro SAVE_CONTEXT 0
    pusha
    push ds
    push es
    push fs
    push gs
    mov ax, KERNEL_DS
    mov ds, ax
    mov es, ax
%endmacro

%macro RESTORE_CONTEXT 0
    pop gs
    pop fs
    pop es
    pop ds
    popa
%endmacro

; ------------------------------------------------------------------------------
; SECTION 4: INTEL HARDWARE EXCEPTIONS (0x00 - 0x0F)
; ------------------------------------------------------------------------------
%assign i 0
%rep 16
global exception_%+i
exception_%+i:
    cli
    SAVE_CONTEXT
    mov ax, i
    push ax
    call _kernel_dump_exception
    add sp, 2
    jmp $
%assign i i+1
%endrep

; ------------------------------------------------------------------------------
; SECTION 5: HARDWARE PROGRAMMABLE INTERRUPT CONTROLLER (8259 PIC) REMAPPING
; ------------------------------------------------------------------------------
remap_pic:
    push ax
    mov al, 0x11
    out PIC1_COMMAND, al
    jmp $+2
    out PIC2_COMMAND, al
    jmp $+2
    mov al, 0x08            ; Master PIC Vector Offset: INT 0x08
    out PIC1_DATA, al
    jmp $+2
    mov al, 0x70            ; Slave PIC Vector Offset: INT 0x70
    out PIC2_DATA, al
    jmp $+2
    mov al, 0x04
    out PIC1_DATA, al
    jmp $+2
    mov al, 0x02
    out PIC2_DATA, al
    jmp $+2
    mov al, 0x01
    out PIC1_DATA, al
    jmp $+2
    out PIC2_DATA, al
    jmp $+2
    pop ax
    ret

; ------------------------------------------------------------------------------
; SECTION 6: PIT HARDWARE TIMER & CONTEXT SWITCHER (IRQ 0 / INT 0x08)
; ------------------------------------------------------------------------------
timer_interrupt:
_timer_interrupt:
    SAVE_CONTEXT

    ; احتساب موقع مؤشر المكدس للمهمة الحالية وحفظه
    mov bx, [current_task]
    mov ax, TASK_SIZE
    mul bx
    mov bx, ax
    mov word [tasks + bx + OFFSET_SP], sp
    mov word [tasks + bx + OFFSET_SS], ss

    ; إرسال إشارة نهاية المقاطعة للـ PIC
    mov al, PIC_EOI
    out PIC1_COMMAND, al

    ; استدعاء المجدل من كود الـ C اختيار المهمة التالية
    call schedule

    ; استعادة سياق المهمة الجديدة المحددة
    mov bx, [current_task]
    mov ax, TASK_SIZE
    mul bx
    mov bx, ax
    mov ss, word [tasks + bx + OFFSET_SS]
    mov sp, word [tasks + bx + OFFSET_SP]

    RESTORE_CONTEXT
    iret

; ------------------------------------------------------------------------------
; SECTION 7: PS/2 KEYBOARD HARDWARE INTERRUPT (IRQ 1 / INT 0x09)
; ------------------------------------------------------------------------------
keyboard_interrupt:
_keyboard_interrupt:
    SAVE_CONTEXT

    ; قراءة الـ Scancode الفعلي من العتاد
    in al, 0x60
    xor ah, ah

    ; دفع الـ Scancode كمعامل ودفع دالة C لتخزينه في الـ Buffer الخاص بالنواة
    push ax
    call kernel_push_key
    add sp, 2

    ; إعلام الـ PIC بانتهاء معالجة المقاطعة العتادية
    mov al, PIC_EOI
    out PIC1_COMMAND, al

    RESTORE_CONTEXT
    iret

; ------------------------------------------------------------------------------
; SECTION 8: eOS SYSTEM CALL API DISPATCHER (INT 0x21 - MS-DOS BRIDGE)
; ------------------------------------------------------------------------------
syscall_handler:
_syscall_handler:
    cli
    SAVE_CONTEXT
    mov bp, sp              ; تثبيت مؤشر القاعدة لقراءة المكدس بشكل آمن وحتمي

    ; فحص سجل AH لمعرفة الطلب وتوجيهه للدالة المناسبة
    cmp ah, 0x4C            ; SYS_EXIT
    je .handle_exit
    cmp ah, 0x01            ; SYS_READ_CHAR
    je .handle_read_char
    cmp ah, 0x02            ; SYS_WRITE_CHAR
    je .handle_write_char
    cmp ah, 0x09            ; SYS_PRINT_STRING
    je .handle_print_str
    cmp ah, 0x48            ; SYS_ALLOC_MEM (k_malloc)
    je .handle_alloc
    cmp ah, 0x11            ; الفرع رقم 17: تشغيل برنامج خارجي عبر الـ FAT16
    je .handle_fat16_exec

    ; إذا كان المعامل غير مدعوم
    jmp .syscall_done

.handle_exit:
    mov bx, [current_task]
    push bx
    call terminate_process
    add sp, 2
    jmp .syscall_done

.handle_read_char:
    call kernel_get_char   ; الدالة تعيد الحرف في مسجل AX
    ; بعد إضافة SAVE_CONTEXT و موازنة الشريحة: موقع AX المحفوظ أصبح عند [bp + 22]
    mov [bp + 22], ax      
    jmp .syscall_done

.handle_write_char:
    xor ax, ax
    mov al, dl             ; الحرف المراد طباعته يمرر عادة في DL
    push ax
    call print_char        
    add sp, 2
    jmp .syscall_done

.handle_print_str:
    push dx                ; مؤشر السلسلة النصية يمرر في DX
    call print_string      
    add sp, 2
    jmp .syscall_done

.handle_alloc:
    push bx                ; عدد البايتات يمرر في BX
    call k_malloc          ; كود الـ C يعيد المؤشر في AX
    add sp, 2

    cmp ax, 0
    jne .alloc_success

    ; رفع الـ Carry Flag في المكدس [bp + 28] لإعلام التطبيق بالفشل (DOS Standard)
    or word [bp + 28], 0x0001
    jmp .syscall_done

.alloc_success:
    mov [bp + 22], ax      ; إعادة عنوان الذاكرة المخصصة في AX للمستخدم
    and word [bp + 28], 0xFFFE ; مسح الـ Carry Flag (علامة النجاح)
    jmp .syscall_done

.handle_fat16_exec:
    push bx                ; تمرير مؤشر اسم البرنامج (الموجود في BX) كمعامل لدالة الـ C
    call _fat16_execute_external
    add sp, 2
    mov [bp + 22], ax      ; إرجاع النتيجة (0 للنجاح، سالب للفشل) في مسجل AX للـ Shell
    jmp .syscall_done

.syscall_done:
    RESTORE_CONTEXT
    sti
    iret

; ------------------------------------------------------------------------------
; SECTION 9: EMERGENCY EXCEPTION DUMP
; ------------------------------------------------------------------------------
_kernel_dump_exception:
    push bp
    mov bp, sp

    ; التحويل القسري لنمط شاشة الـ BIOS النظيف
    mov ax, 0x0003
    int 0x10

    ; طباعة رسالة الفشل العام على شاشة حمراء حماية للنظام
    mov ax, 0xB800
    mov es, ax
    xor di, di
    mov cx, 2000
    mov ax, 0x4F20          ; خلفية حمراء، خط أبيض
    rep stosw

    mov di, 160
    mov si, msg_panic_banner
.loop_p:
    lodsb
    or al, al
    jz .halt_p
    mov ah, 0x4F
    stosw
    jmp .loop_p

.halt_p:
    cli
    hlt
    jmp .halt_p

section .data
msg_panic_banner db " [eOS CRITICAL SYSTEM EXCEPTION - CPU KERNEL PANIC] ", 0

