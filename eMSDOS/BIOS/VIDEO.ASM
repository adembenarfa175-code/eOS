; =====================================================================
; eOS Low-Level Video Subsystem - BIOS/VIDEO.ASM
; Developer: Professional
; Purpose: Direct Text Mode Display Management via Assembly
; =====================================================================


section .text

; عمل Scroll للشاشة عند امتلاء الأسطر
; C Prototype: void bios_scroll_window(unsigned char lines);
global _bios_scroll_window
global _bios_scroll_window
_bios_scroll_window:
    push bp
    mov bp, sp
    push bx
    push cx
    push dx
    
    mov ah, 0x06        ; وظيفة الـ Scroll Up في البيوس
    mov al, [bp+4]      ; عدد الأسطر المراد رفعها
    mov bh, 0x07        ; السمة (أبيض على أسود)
    xor cx, cx          ; الزاوية العليا اليسرى (0,0)
    mov dx, 0x184F      ; الزاوية السفلى اليمنى (24,79)
    int 0x10
    
    pop dx
    pop cx
    pop bx
    pop bp
    ret

; تحريك مؤشر الكتابة في مكان محدد
; C Prototype: void bios_set_cursor(unsigned char row, unsigned char col);
global _bios_set_cursor
global _bios_set_cursor
_bios_set_cursor:
    push bp
    mov bp, sp
    push bx
    push dx
    
    mov ah, 0x02        ; وظيفة تعيين موقع المؤشر
    xor bh, bh          ; رقم الصفحة (0)
    mov dh, [bp+4]      ; السطر (Row)
    mov dl, [bp+6]      ; العمود (Col)
    int 0x10
    
    pop dx
    pop bx
    pop bp
    ret
