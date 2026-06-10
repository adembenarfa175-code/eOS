; ==============================================================================
; eOS Windows 95 Subsystem - 32-Bit Core Interrupt Handlers (ISR32.ASM)
; Developer: Professional
; Architecture: x86 Protected Mode (32-bit)
; Purpose: Capturing V86 Exceptions & Multiplexing INT 0x21 to C VMM Monitor
; ==============================================================================
[bits 32]

global exception_13_flat_handler
extern handle_v86_gpf

; معرفات مقاطع البيانات السيادية في جدول الـ GDT الخاص بنواة e95
KERNEL_DATA_SEL  equ 0x10  

exception_13_flat_handler:
    ; عند حدوث Exception 13 (GPF) داخل نمط V86، يقوم المعالج تلقائياً بدفع:
    ; [v86_gs, v86_fs, v86_es, v86_ds, v86_ss, v86_esp, eflags, cs, eip, error_code]
    
    ; الآن نقوم يدعّم المكدس بباقي أجزاء هيكلية V86Context المحددة في e95.h:
    push ds
    push fs
    push es
    push gs
    pushad                  ; يدفع EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI

    ; تحويل مسجلات المقاطع الخاصة بالمعالج إلى مقطع بيانات النواة 32-بت المستقر
    mov ax, KERNEL_DATA_SEL
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; تمرير مؤشر المكدس الحالي (والذي يمثل بداية الـ V86Context Struct) كمعامل لدالة C
    push esp
    call handle_v86_gpf
    add esp, 4              ; تنظيف معامل الدالة من المكدس

    ; استعادة السياق بالترتيب المعكوس الصارم
    popad
    pop gs
    pop es
    pop fs
    pop ds
    
    ; تنظيف الـ Error Code الذي دفعه المعالج تلقائياً للاستثناء 13
    add esp, 4              
    
    iretd                   ; العودة السيادية بنمط 32-بت إلى الآلة الافتراضية للـ DOS
