; =====================================================================
; eOS Low-Level Segment Helpers - LIB/SEGMENT.ASM
; Developer: Professional
; Purpose: Providing C-Compiler with 16-bit Segment Manipulation
; =====================================================================

global _peek_byte
global _poke_byte
global _get_ds
global _set_ds

section .text

; قراءة بايت من Segment ونطاق (Offset) معين
; C Prototype: unsigned char peek_byte(unsigned short seg, unsigned short offset);
_peek_byte:
    push bp
    mov bp, sp
    push es
    
    mov es, [bp+4]    ; Segment
    mov bx, [bp+6]    ; Offset
    mov al, [es:bx]   ; قراءة البايت في مسجل AL
    xor ah, ah        ; تنظيف المسجل العلوي
    
    pop es
    pop bp
    ret

; كتابة بايت إلى Segment ونطاق معين
; C Prototype: void poke_byte(unsigned short seg, unsigned short offset, unsigned char val);
_poke_byte:
    push bp
    mov bp, sp
    push es
    
    mov es, [bp+4]    ; Segment
    mov bx, [bp+6]    ; Offset
    mov al, [bp+8]    ; Value
    mov [es:bx], al   ; الكتابة المباشرة في الذاكرة
    
    pop es
    pop bp
    ret

; الحصول على قيمة مسجل البيانات الحالي
_get_ds:
    mov ax, ds
    ret

; تعيين قيمة جديدة لمسجل البيانات
_set_ds:
    push bp
    mov bp, sp
    mov ax, [bp+4]
    mov ds, ax
    pop bp
    ret

