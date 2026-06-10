; ==============================================================================
; eOS PRIMARY BOOT SECTOR (boot.asm)
; Developer: Professional
; Architecture: x86 Real Mode -> Protected Mode Transition
; Purpose: FAT32 BPB Preservation & BOOTMGR.EXE Execution Bridge
; ==============================================================================
[bits 16]
[org 0x7C00]

jmp short boot_start
nop

; --- FAT32 Boot Parameter Block (BPB) القياسي والمطلوب لمحرك السي ---
OEM_Name           db "eOS_Core"
BytesPerSector     dw 512
SectorsPerCluster  db 8
ReservedSectors    dw 32
NumberOfFATs       db 2
RootEntriesCount   dw 0
TotalSectors16     dw 0
MediaDescriptor    db 0xF8
SectorsPerFAT16    dw 0
SectorsPerTrack    dw 18
HeadsCount         dw 2
HiddenSectors      dd 0
TotalSectors32     dd 2880

; امتدادات FAT32
SectorsPerFAT32    dd 0xEF0
ExtFlags           dw 0
FatVersion         dw 0
RootCluster        dd 2
FsInfoSector       dw 1
BkBootSector       dw 6
Reserved           times 12 db 0
DriveNumber        db 0x80
Reserved1          db 0
BootSignature      db 0x29
VolumeID           dd 0xDEADC0DE
VolumeLabel        db "EOS_SYSTEM "
FileSystemType     db "FAT32   "

boot_start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    ; طباعة رسالة ترحيبية أولية من العتاد
    mov si, msg_load
print_msg:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp print_msg
.done:

    ; [📡 تمرير العنونة الحتمية]
    ; سنقوم بحفظ عنوان الـ BPB الحقيقي (الموجود عند 0x7C03) في مسجل ESI
    ; لكي يستطيع مدير الإقلاع المكتوب بالـ C التقاطه وقراءته لبناء الـ FAT32
    mov esi, 0x7C03

    ; انتقال النمط القسري إلى الـ Protected Mode 32-bit
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; قفزة بعيدة لتطهير مكدس التعليمات والدخول في الـ 32 بت
    jmp 0x08:init_pm

[bits 32]
init_pm:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; القفز مباشرة إلى مدير الإقلاع الشامل المشحون في الذاكرة
    ; نمرر الـ ESI (مؤشر الـ BPB) كمعامل أول للدالة bootmgr_main
    push esi
    mov eax, 0x200000 ; عنوان Image Base المتفق عليه لـ BOOTMGR.EXE
    call eax

    jmp $

; --- Global Descriptor Table (GDT) المصغر للانتقال ---
gdt_start:
    dd 0, 0
gdt_code:
    dw 0xFFFF, 0
    db 0, 0x9A, 0xCF, 0
gdt_data:
    dw 0xFFFF, 0
    db 0, 0x92, 0xCF, 0
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

msg_load db "eOS Hardware Boot sector active...", 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xAA55
