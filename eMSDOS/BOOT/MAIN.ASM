[bits 16]
[org 0x7c00]            ; العنوان الفعلي للبوتلودر

jmp short START
nop

; ---------------------------------------------------------
; BIOS Parameter Block (BPB) - DOS 4.0 Format
; ---------------------------------------------------------
OemName         db "eOS 4.0 "       ; اسم نظامك (8 بايت)
ByteSec         dw 512              ; حجم القطاع
SecPerClust     db 8                ; قطاعات لكل Cluster
cSecRes         dw 1                ; القطاعات المحجوزة
cFat            db 2                ; عدد جداول FAT
DirNum          dw 512              ; عدد مدخلات المجلد الجذري
cTotSec         dw 20399            ; إجمالي القطاعات (4*17*305-1)
MEDIA           db 0xF8             ; نوع الميديا
cSecFat         dw 8                ; قطاعات جدول FAT
SECLIM          dw 17               ; قطاعات لكل مسار
HDLIM           dw 4                ; عدد الرؤوس
cSecHid_L       dw 1                ; القطاعات المخفية (جزء منخفض)
cSecHid_H       dw 0                ; القطاعات المخفية (جزء مرتفع)
ctotsec_L       dw 0                ; إجمالي القطاعات لـ 32-bit
ctotsec_H       dw 0                
Phydrv          db 0x80             ; رقم القرص (80h = قرص صلب)
Curhd           db 0                ; الرأس الحالي
Ext_Boot_Sig    db 41               ; توقيع الإقلاع الممتد
Boot_Serial     dd 0                ; الرقم التسلسلي
Boot_Vol_Label  db "eOS SYSTEM "    ; اسم القرص (11 بايت)
Boot_System_id  db "FAT12   "       ; نوع نظام الملفات (8 بايت)

; ---------------------------------------------------------
; المتغيرات (تم نقلها لعنوان آمن بعد البوتلودر مباشرة 0x7E00)
; ---------------------------------------------------------
%define Sec9      0x7E00
%define BIOS$_L   0x7E0B
%define BIOS$_H   0x7E0D
%define CURTRK    0x7E0F
%define CURSEC    0x7E11
%define DIR$_L    0x7E12
%define Dir$_H    0x7E14
%define CURHD     0x7E16    ; <--- أضف هذا السطر هنا لحل المشكلة فوراً

; ---------------------------------------------------------
; بداية كود الإقلاع
; ---------------------------------------------------------
START:
    cli                     ; إيقاف المقاطعات لحين إعداد الـ Stack
    xor ax, ax
    mov ss, ax              ; SS = 0
    mov sp, 0x7c00          ; الـ Stack ينمو للأسفل من 7C00
    push ss
    pop es                  ; ES = 0

    ; نسخ جدول إعدادات القرص الافتراضي من الـ BIOS وتعديله
    mov bx, 0x1E * 4        ; عنوان مقاطعة جدول القرص
    lds si, [ss:bx]
    push ds
    push si
    push ss
    push bx
    
    mov di, Sec9            ; نسخ الجدول إلى الذاكرة الآمنة
    mov cx, 11
    cld
    rep movsb
    
    push es
    pop ds                  ; DS = ES = 0
    
    mov byte [Sec9 + 4], 0x0F ; تعديل وقت استقرار الرأس
    mov cl, byte [SECLIM]
    mov byte [Sec9 + 4], cl   ; نهاية المسار
    
    ; تحديث المؤشر ليشير لجدولنا الجديد
    mov [bx+2], ax
    mov [bx], word Sec9
    
    sti                     ; إعادة تفعيل المقاطعات

    ; إعادة ضبط القرص
    int 0x13
    jc CKErr

    ; حساب موقع بداية الـ Root Directory
    xor ax, ax
    cmp [cTotSec], ax
    je Dir_Cont
    mov cx, [cTotSec]
    mov [ctotsec_L], cx

Dir_Cont:
    mov al, [cFat]
    mul word [cSecFat]
    add ax, [cSecHid_L]
    adc dx, [cSecHid_H]
    add ax, [cSecRes]
    adc dx, 0
    mov [DIR$_L], ax
    mov [Dir$_H], dx
    mov [BIOS$_L], ax
    mov [BIOS$_H], dx

    ; حساب حجم الـ Directory للوصول إلى منطقة البيانات
    mov ax, 32              ; حجم مدخل الـ Directory (cbDirEnt)
    mul word [DirNum]
    mov bx, [ByteSec]
    add ax, bx
    dec ax
    div bx
    add [BIOS$_L], ax
    adc word [BIOS$_H], 0

    ; تحميل أول قطاع من الـ Directory للبحث عن النواة
    mov bx, 0x0500          ; تحميله في العنوان 0500h
    mov dx, [Dir$_H]
    mov ax, [DIR$_L]
    call DODIV
    jc CKErr
    
    mov al, 1               ; قراءة قطاع واحد
    call DOCALL
    jb CKErr

    ; البحث عن ملف النواة (IO.SYS)
    mov di, bx
    mov cx, 11
    mov si, BIO
    repz cmpsb
    jnz CKErr

    ; البحث عن النواة الثانية (MSDOS.SYS) - اختياري
    lea di, [bx+0x20]
    mov si, DOS
    mov cx, 11
    repz cmpsb
    jz DoLoad

CKErr:
    mov si, SYSMSG
ErrOut:
    lodsb
    or al, al
    jz Load_Failure
    mov ah, 0x0E
    mov bx, 7
    int 0x10
    jmp ErrOut

Load_Failure:
    xor ah, ah
    int 0x16                ; انتظار ضغطة مفتاح
    int 0x19                ; إعادة الإقلاع

; ---------------------------------------------------------
; تحميل النواة إلى الذاكرة
; ---------------------------------------------------------
DoLoad:
    mov bx, 0x0700          ; العنوان الذي ستحمل فيه النواة (BioOff)
    mov cx, 3               ; عدد القطاعات المراد تحميلها
    mov ax, [BIOS$_L]
    mov dx, [BIOS$_H]

Do_While:
    push ax
    push dx
    push cx
    call DODIV
    jc CKErr
    mov al, 1
    call DOCALL
    pop cx
    pop dx
    pop ax
    jc CKErr
    add ax, 1
    adc dx, 0
    add bx, [ByteSec]
    loop Do_While

DISKOK:
    mov ch, [MEDIA]
    mov dl, [Phydrv]
    mov bx, [BIOS$_L]
    mov ax, [BIOS$_H]
    jmp 0x0070:0000         ; القفزة الكبرى للنواة (JMP FAR PTR BIOS)

; ---------------------------------------------------------
; دوال مساعدة (تحويل رقم القطاع إلى C/H/S)
; ---------------------------------------------------------
DODIV:
    cmp dx, [SECLIM]
    jae DivOverFlow
    div word [SECLIM]
    inc dl
    mov [CURSEC], dl
    xor dx, dx
    div word [HDLIM]
    mov [CURHD], dl
    mov [CURTRK], ax
    clc
    ret
DivOverFlow:
    stc
    ret

DOCALL:
    mov ah, 0x02            ; أمر القراءة
    mov dx, [CURTRK]
    mov cl, 6
    shl dh, cl
    or dh, [CURSEC]
    mov cx, dx
    xchg ch, cl
    mov dl, [Phydrv]
    mov dh, [CURHD]
    int 0x13
    ret

; ---------------------------------------------------------
; البيانات النصية وأسماء الملفات
; ---------------------------------------------------------
BIO     db "IO      SYS"
DOS     db "MSDOS   SYS"
SYSMSG  db "Non-System disk or disk error.", 13, 10, 0

; ---------------------------------------------------------
; إكمال الحجم إلى 512 بايت وتوقيع الإقلاع
; ---------------------------------------------------------
times 510-($-$$) db 0       ; ملء الباقي بالأصفار
dw 0xaa55                   ; توقيع الـ BIOS
