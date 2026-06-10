; =====================================================================
; eOS Low-Level Disk Subsystem - BIOS/DISK.ASM
; Developer: Professional
; Purpose: Direct CHS Sector Sector Slicing via INT 13h
; =====================================================================

global _bios_read_sectors

section .text

; قراءة قطاعات من القرص إلى الذاكرة
; C Prototype: int bios_read_sectors(u16 drive, u16 cylinder, u16 head, u16 sector, u16 count, u16 segment, u16 offset);
_bios_read_sectors:
    push bp
    mov bp, sp
    push bx
    push cx
    push dx
    push es
    
    mov ax, [bp+14]     ; تحميل الـ Destination Segment
    mov es, ax
    mov bx, [bp+16]     ; تحميل الـ Destination Offset
    
    mov ah, 0x02        ; أمر القراءة من البيوس
    mov al, [bp+12]     ; عدد القطاعات (Sector Count)
    
    ; إعداد إحداثيات الـ CHS
    mov ch, [bp+6]      ; الجزء السفلي من الـ Cylinder
    mov cl, [bp+10]     ; رقم القطاع الأول (Sector Number)
    mov dh, [bp+8]      ; رقم الرأس (Head Number)
    mov dl, [bp+4]      ; رقم القرص (Drive Number: 0=Floppy, 0x80=HDD)
    
    int 0x13
    jc .error           ; القفز في حال وجود خطأ عتادي
    
    xor ax, ax          ; إرجاع 0 في حال النجاح
    jmp .done
    
.error:
    xor ax, ax
    mov al, ah          ; إرجاع رمز الخطأ القادم من مسجل البيوس
    
.done:
    pop es
    pop dx
    pop cx
    pop bx
    pop bp
    ret
